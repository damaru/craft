#include "splice_seq.h"

#include <stdlib.h>
#include <string.h>

#include "sema/sema.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"
#include "token_int.h"

/* Q152 sequence splices, Option B: the list position decides the grammar of
 * every element a splice contributes (see splice_seq.h for the decision and
 * for why a stamped category is not consulted).
 *
 * A position is one of two shapes, and both are re-parsed here rather than
 * checked against the value:
 *
 *   - a comma list (arguments, type arguments, generic parameters, `where`
 *     constraints, field initialisers, array and tuple elements, match arms).
 *     The separators belong to the position, so the run is split at its
 *     top-level commas; arms, parameters, constraints and field initialisers
 *     are parsed inside the one-element form that has their grammar
 *     (`match 0 { E }`, `fn f(E)() {}`, `fn f() where E {}`, `S { E }`),
 *     because the parser has no entry point for those list categories alone;
 *   - a juxtaposed sequence (the items of a `decl` quote, the statements of a
 *     block), which has no separator: the run is parsed once in the sequence
 *     category and the grammar itself decides where one element ends.
 *
 * Every fragment is position-padded (ISS-141).  A value that kept no token
 * run is re-lexed from its node's span through ct_lex_span (interp_call.c),
 * which registers the fragment under the original path at the original line
 * and column; a wrapped parse passes the body's tokens through unchanged and
 * gives the wrapper its own file.  A diagnostic raised on an element therefore
 * names the file, line and column the element was written at. */

typedef struct NodeVec {
    const Node **v;
    uint32_t n, cap;
} NodeVec;

typedef struct TokBuf {
    Token *v;
    uint32_t n, cap;
} TokBuf;

static uint32_t trim_eof(const Token *t, uint32_t n) {
    while (n && t && t[n - 1].kind == TK_EOF)
        n--;
    return n;
}

static bool is_seq_kind(CtKind k) {
    return k == CV_SLICE || k == CV_ARRAY || k == CV_TUPLE || k == CV_TOKBUF;
}

/* The category of one element of POS: what a single element parses as. */
static ParseCat elem_cat(CtSeqPos pos) {
    switch (pos) {
    case CTSEQ_TYPE_ARGS: return PC_TYPE;
    case CTSEQ_PARAMS: case CTSEQ_CONSTRAINTS: case CTSEQ_ITEMS: return PC_ITEM;
    case CTSEQ_STMTS: return PC_STMT;
    default: return PC_EXPR;
    }
}

/* The list category of POS, for a diagnostic: it names the position the
 * element had to fit ("argument list", "match arm list", ...). */
static ParseCat pos_cat(CtSeqPos pos) {
    switch (pos) {
    case CTSEQ_ARGS: return PC_ARGS;
    case CTSEQ_TYPE_ARGS: return PC_TYPE_ARGS;
    case CTSEQ_PARAMS: return PC_PARAMS;
    case CTSEQ_CONSTRAINTS: return PC_CONSTRAINTS;
    case CTSEQ_FIELD_INITS: return PC_FIELD_INITS;
    case CTSEQ_ARRAY_ELEMS: return PC_ARRAY_ELEMS;
    case CTSEQ_TUPLE_ELEMS: return PC_TUPLE_ELEMS;
    case CTSEQ_ARMS: return PC_ARMS;
    case CTSEQ_ITEMS: return PC_ITEMS;
    case CTSEQ_STMTS: return PC_STMTS;
    }
    return PC_EXPR;
}

/* Whether the grammar requires at least one element at POS. */
static bool required_drop(CtSeqPos pos) {
    return pos == CTSEQ_PARAMS || pos == CTSEQ_CONSTRAINTS || pos == CTSEQ_TYPE_ARGS;
}

/* Push a clone of N with ORG as its origin.  A re-parsed element is fresh
   syntax with no expansion origin and gets 0; a node that was already parsed
   keeps its own (push_node_as). */
static void push_node_org(Sema *s, NodeVec *v, const Node *n, OriginId org) {
    const Node *c;

    if (!n)
        return;
    c = ast_splice_clone(s->ast, n, org);
    if (v->n == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->v = xrealloc(v->v, v->cap * sizeof *v->v);
    }
    v->v[v->n++] = c;
}

static void push_node(Sema *s, NodeVec *v, const Node *n) {
    push_node_org(s, v, n, 0);
}

/* A clone that keeps the node's own origin: a node that was already parsed
 * belongs to the syntax it came from, so its hygiene must not be reset the way
 * a re-parsed element's is (CM-H3).  Cloning it twice -- once with n->org and
 * then again with 0 inside push_node -- threw the origin away, which is the
 * opposite of what the comment promises: the element lost its expansion stamp,
 * so hygiene (hyg_of) saw caller source and a diagnostic raised inside it had
 * no "in expansion of" frame. */
static void push_node_as(Sema *s, NodeVec *v, const Node *n) {
    if (!n)
        return;
    push_node_org(s, v, n, n->org);
}

/* A value that carries a parsed node but no token run is already syntax: when
 * that node is a whole list of POS, its elements are the splice's elements and
 * they keep the spans (and origins) they were parsed with.  A single element
 * that is not a list is re-lexed from its span instead, so the position's
 * grammar -- not the category the node was parsed in -- decides. */
static bool node_list_of(CtSeqPos pos, const Node *n, NodeList *out) {
    switch (pos) {
    case CTSEQ_ARMS:
        if (n->kind == NK_MATCH || n->kind == NK_SEQ) {
            *out = n->list;
            return true;
        }
        return false;
    case CTSEQ_PARAMS:
        if (n->kind == NK_FN || n->kind == NK_SEQ) {
            *out = n->list;
            return true;
        }
        return false;
    case CTSEQ_CONSTRAINTS:
        if (n->kind == NK_FN && n->d && n->d->kind == NK_WHERE) {
            *out = n->d->list;
            return true;
        }
        return false;
    case CTSEQ_FIELD_INITS:
        if (n->kind == NK_STRUCT_LIT) {
            *out = n->list;
            return true;
        }
        return false;
    default:
        if (n->kind == NK_SEQ || n->kind == NK_FILE) {
            *out = n->list;
            return true;
        }
        return false;
    }
}

static NodeList freeze(Sema *s, NodeVec *v) {
    NodeList r = { NULL, 0 };
    const Node **a;

    if (!v->n)
        return r;
    a = arena_alloc(s->arena, v->n * sizeof *a);
    memcpy(a, v->v, v->n * sizeof *a);
    r.v = a;
    r.n = v->n;
    return r;
}

/* E605 for a splice in a list position.  The diagnostic lands at the splice
 * and names it and the element: an element that is wrong for its position is
 * a fact about the splice, not a later "construct not implemented" or "match
 * has no arms" from the grammar the splice should have produced. */
static void splice_error(Sema *s, Pos at, ParseCat cat, int elem, Sym name) {
    const char *what = ct_parse_cat_name((int)cat);

    if (name && elem >= 0)
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "splice `$%s` does not parse as %s: element %d",
                  node_text(s->ast, name), what, elem);
    else if (name)
        sema_diag(s, SEV_ERROR, 605, at, 0, "splice `$%s` does not parse as %s",
                  node_text(s->ast, name), what);
    else if (elem >= 0)
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "quote body does not parse as %s: splice element %d", what, elem);
    else
        sema_diag(s, SEV_ERROR, 605, at, 0, "quote body does not parse as %s", what);
}

/* The token run of a token value.  A value that kept no token run is re-lexed
 * from its node's span by ct_lex_span, which pads the fragment with the
 * original line and column (ISS-141): the tokens keep the position of the
 * source the value was written in. */
static bool val_toks(Sema *s, const CtVal *v, TokSlice *ts) {
    if (!v || v->k != CV_TOKEN)
        return false;
    if (v->as.tok.toks.n) {
        ts->v = v->as.tok.toks.v;
        ts->n = trim_eof(ts->v, v->as.tok.toks.n);
        return ts->n > 0;
    }
    if (v->as.tok.node) {
        *ts = ct_lex_span(s, v->as.tok.node);
        ts->n = trim_eof(ts->v, ts->n);
        return ts->n > 0;
    }
    return false;
}

/* The token runs of V's elements: one per element of a sequence value, and one
 * for a single token value (which is a splice of one element). */
static bool val_runs(Sema *s, const CtVal *v, TokSlice **out, uint32_t *nout) {
    TokSlice *runs;
    uint32_t n = 0, i;

    *out = NULL;
    *nout = 0;
    if (!v)
        return false;
    if (v->k == CV_TOKEN) {
        runs = arena_alloc(s->arena, sizeof *runs);
        if (!val_toks(s, v, &runs[0]))
            return false;
        *out = runs;
        *nout = 1;
        return true;
    }
    if (!is_seq_kind(v->k))
        return false;
    runs = arena_alloc(s->arena, (ctv_seq_len(v) ? ctv_seq_len(v) : 1) * sizeof *runs);
    for (i = 0; i < ctv_seq_len(v); i++) {
        const CtVal *el = ctv_seq_at(v, i);

        if (!val_toks(s, el, &runs[n]))
            return false;               /* element N is not syntax (E605 by caller) */
        n++;
    }
    *out = runs;
    *nout = n;
    return true;
}

static const Node *parse_elem(Sema *, CtSeqPos, const Token *, uint32_t);

static bool tokbuf_has_fixed_elem(const CtVal *v) {
    if (!v || v->k != CV_TOKBUF)
        return false;
    for (size_t i = 0; i < v->as.tokbuf.n; i++) {
        const CtVal *el = v->as.tokbuf.v[i];

        if (!el || el->k != CV_TOKEN)
            return false;
        if (el->as.tok.node || el->as.tok.binds)
            return true;
    }
    return false;
}

/* Splice a Tokens sequence element by element.  A quote element carrying its
 * own captured environment is instantiated here in the target grammar, so its
 * macro-origin and caller-origin sub-nodes keep their own stamps; an element
 * that already carries a node in the right category is inserted directly. */
static bool tokbuf_elems(Sema *s, CtSeqPos pos, Sym name, const CtVal *v, Pos at,
                         NodeVec *out) {
    ParseCat ec = elem_cat(pos);
    ParseCat qc = ec;

    switch (pos) {
    case CTSEQ_PARAMS: qc = PC_PARAMS; break;
    case CTSEQ_CONSTRAINTS: qc = PC_CONSTRAINTS; break;
    case CTSEQ_FIELD_INITS: qc = PC_FIELD_INITS; break;
    case CTSEQ_ARMS: qc = PC_ARMS; break;
    default: break;
    }

    for (size_t i = 0; i < v->as.tokbuf.n; i++) {
        const CtVal *el = v->as.tokbuf.v[i];
        const Node *node = NULL;

        if (!el || el->k != CV_TOKEN) {
            splice_error(s, at, pos_cat(pos), (int)i, name);
            return false;
        }
        if (el->as.tok.node &&
            (el->as.tok.node->kind == NK_QUOTE || el->as.tok.node->kind == NK_TOKTREE ||
             el->as.tok.binds)) {
            node = ct_quote_instantiate_tok(s, el, qc, at);
            if (!node) {
                splice_error(s, at, pos_cat(pos), (int)i, name);
                return false;
            }
            if (node->kind == NK_SEQ) {
                for (uint32_t k = 0; k < node->list.n; k++)
                    push_node_as(s, out, node->list.v[k]);
            } else {
                push_node_as(s, out, node);
            }
            continue;
        }
        if (el->as.tok.node && (int)el->as.tok.cat == (int)ec) {
            push_node_as(s, out, el->as.tok.node);
            continue;
        }
        {
            TokSlice ts;

            if (!val_toks(s, el, &ts)) {
                splice_error(s, at, pos_cat(pos), (int)i, name);
                return false;
            }
            node = parse_elem(s, pos, ts.v, ts.n);
            if (!node) {
                splice_error(s, at, pos_cat(pos), (int)i, name);
                return false;
            }
            if (el->as.tok.node && el->as.tok.node->org)
                push_node_org(s, out, node, el->as.tok.node->org);
            else
                push_node(s, out, node);
        }
    }
    return true;
}

/* One run holding every element's tokens, in order: the reading in which the
 * grammar, not the element boundaries of `children`, decides where one element
 * ends. */
static TokSlice run_concat(Sema *s, const TokSlice *runs, uint32_t nr) {
    uint32_t total = 0, w = 0, i, k;
    Token *v;

    for (i = 0; i < nr; i++)
        total += runs[i].n;
    v = arena_alloc(ast_arena(s->ast), (total ? total : 1) * sizeof *v);
    for (i = 0; i < nr; i++)
        for (k = 0; k < runs[i].n; k++)
            v[w++] = runs[i].v[k];
    return (TokSlice){ v, w };
}

/* Lex a synthetic wrapper (`fn f(`, `match 0 { `, ...).  The wrapper gets its
 * own file: the body's tokens are passed through unchanged, so the body keeps
 * its real position while a diagnostic that lands on the wrapper itself still
 * has a source location. */
static TokVec lex_text(Sema *s, const char *text) {
    FileId f = srcmap_add(s->map, "<splice-grammar>", text, strlen(text));
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);

    if (nerr)
        return (TokVec){ NULL, 0 };
    return tv;
}

/* A successful parse must also consume its last token: parse_tokens does not
 * check that it reached the end, so `1 2` would otherwise parse as the
 * expression `1` and swallow the second element.  This is the boundary test
 * the grammar itself makes, and a run with tokens left over is simply not that
 * list. */
static const Node *parse_run_checked(Sema *s, const Token *t, uint32_t n, ParseCat cat) {
    const Node *root = ct_quote_try_toks(s, t, n, cat);

    if (!root || !n)
        return root;
    if (root->span.file != t[n - 1].file || root->span.hi != t[n - 1].hi)
        return NULL;
    return root;
}

static void wrap_text(CtSeqPos pos, const char **pre, const char **post) {
    switch (pos) {
    case CTSEQ_PARAMS: *pre = "fn f("; *post = ")() {}"; break;
    case CTSEQ_CONSTRAINTS: *pre = "fn f() where "; *post = " {}"; break;
    case CTSEQ_FIELD_INITS: *pre = "S { "; *post = " }"; break;
    default: *pre = "match 0 { "; *post = " }"; break;   /* CTSEQ_ARMS */
    }
}

/* The wrapper's own tokens: PRE and POST are lexed as one string, so both
 * parts live in one file and a parse that reaches the closing token can be
 * checked against it.  NP is the number of PRE's tokens. */
static Token *wrap_tokens(Sema *s, const char *pre, const char *post, uint32_t *np,
                          uint32_t *nall) {
    Sb b = { 0 };
    TokVec a, all;
    Token *v;

    sb_init(&b);
    sb_puts(&b, pre);
    sb_putc(&b, ' ');
    sb_puts(&b, post);
    a = lex_text(s, pre);
    all = lex_text(s, sb_str(&b));
    sb_free(&b);
    if (!a.n || !all.n || all.n <= a.n) {
        *np = 0;
        *nall = 0;
        return NULL;
    }
    *np = a.n - 1;                      /* lex_file appends TK_EOF */
    *nall = all.n - 1;
    v = arena_alloc(ast_arena(s->ast), all.n * sizeof *v);
    memcpy(v, all.v, all.n * sizeof *v);
    return v;
}

/* Parse one element with the surrounding tokens its grammar needs.  T/N is the
 * element's own run; the nodes that come back are built from those tokens, so
 * their spans are the element's own. */
static const Node *parse_wrapped(Sema *s, CtSeqPos pos, const Token *t, uint32_t n) {
    const char *pre, *post;
    Token *w;
    Token *v;
    uint32_t np = 0, nall = 0, i, k = 0, m = 0;
    ParseCat cat = (pos == CTSEQ_ARMS || pos == CTSEQ_FIELD_INITS) ? PC_EXPR : PC_ITEM;

    wrap_text(pos, &pre, &post);
    w = wrap_tokens(s, pre, post, &np, &nall);
    if (!w)
        return NULL;
    v = arena_alloc(ast_arena(s->ast), (nall + n + 1) * sizeof *v);
    for (i = 0; i < np; i++)
        v[k++] = w[i];
    for (i = 0; i < n; i++)
        v[k++] = t[i];
    for (i = np; i < nall; i++)
        v[k++] = w[i];
    m = k;
    return parse_run_checked(s, v, m, cat);
}

/* The elements extracted from a wrapper must be the form's own elements: a
 * token run the parser recovered into something else (`$k` where an arm was
 * required) is not this list, and must be reported rather than passed on as a
 * half-built element. */
static bool all_kind(const NodeList *l, NodeKind k) {
    for (uint32_t i = 0; i < l->n; i++)
        if (!l->v[i] || l->v[i]->kind != k)
            return false;
    return true;
}

static bool wrap_extract(CtSeqPos pos, const Node *root, NodeList *out) {
    NodeList l;

    switch (pos) {
    case CTSEQ_PARAMS:
        if (root->kind != NK_FN)
            return false;
        l = root->list;
        break;
    case CTSEQ_CONSTRAINTS:
        if (root->kind != NK_FN || !root->d || root->d->kind != NK_WHERE)
            return false;
        l = root->d->list;
        break;
    case CTSEQ_FIELD_INITS:
        if (root->kind != NK_STRUCT_LIT)
            return false;
        l = root->list;
        break;
    case CTSEQ_ARMS:
        if (root->kind != NK_MATCH)
            return false;
        l = root->list;
        break;
    default:
        return false;
    }
    if (!all_kind(&l, pos == CTSEQ_ARMS ? NK_ARM :
                       pos == CTSEQ_FIELD_INITS ? NK_FIELD_INIT :
                       pos == CTSEQ_PARAMS ? NK_PARAM : NK_CONSTRAINT))
        return false;
    *out = l;
    return true;
}

/* Parse one element of POS, without reporting: the caller has another reading
 * of the same tokens to try before it reports. */
static const Node *parse_elem(Sema *s, CtSeqPos pos, const Token *t, uint32_t n) {
    const Node *root;
    NodeList l;

    n = trim_eof(t, n);
    if (!n)
        return NULL;
    switch (pos) {
    case CTSEQ_PARAMS: case CTSEQ_CONSTRAINTS: case CTSEQ_FIELD_INITS: case CTSEQ_ARMS:
        root = parse_wrapped(s, pos, t, n);
        if (!root || !wrap_extract(pos, root, &l) || l.n != 1)
            return NULL;
        return l.v[0];
    default:
        return parse_run_checked(s, t, n, elem_cat(pos));
    }
}

/* Parse T/N as the contents of the list at POS; the grammar finds the elements
 * and their boundaries.  Silent: false means "this run is not that list". */
static bool list_of_run(Sema *s, CtSeqPos pos, const Token *t, uint32_t n, NodeList *out) {
    const Node *root;

    *out = (NodeList){ NULL, 0 };
    switch (pos) {
    case CTSEQ_ITEMS: case CTSEQ_STMTS: {
        root = parse_run_checked(s, t, n, pos == CTSEQ_ITEMS ? PC_ITEMS : PC_STMTS);
        if (!root || root->kind != NK_SEQ)
            return false;
        *out = root->list;
        return true;
    }
    case CTSEQ_PARAMS: case CTSEQ_CONSTRAINTS: case CTSEQ_FIELD_INITS: case CTSEQ_ARMS:
        root = parse_wrapped(s, pos, t, n);
        return root && wrap_extract(pos, root, out);
    default: {
        /* A comma list: the commas are the position's, so split there and parse
         * one element per segment. */
        NodeVec v = { 0 };
        uint32_t start = 0, i;
        int depth = 0;

        for (i = 0; i <= n; i++) {
            bool split = i == n;

            if (!split && t[i].kind == TK_PUNCT) {
                if (t[i].id == P_LPAREN || t[i].id == P_LBRACK || t[i].id == P_LBRACE)
                    depth++;
                else if (t[i].id == P_RPAREN || t[i].id == P_RBRACK || t[i].id == P_RBRACE) {
                    if (depth > 0)
                        depth--;
                } else if (depth == 0 && t[i].id == P_COMMA) {
                    split = true;
                }
            }
            if (!split)
                continue;
            if (i > start) {
                const Node *e = parse_elem(s, pos, t + start, i - start);

                if (!e) {
                    free(v.v);
                    return false;
                }
                push_node(s, &v, e);
            }
            start = i + 1;
        }
        *out = freeze(s, &v);
        free(v.v);
        return true;
    }
    }
}

/* Parse the elements of one splice into OUT, in the grammar of POS.
 *
 * Option B: the position decides, not a category stamped on the value by the
 * quote (or by the argument) it came from.  Two readings are tried, both a
 * re-parse in POS's grammar:
 *
 *  1. the elements' tokens as one run.  This is what makes a splice of a token
 *     tree's children work: `fn`, `added`, `(`, ... of a quote's items are one
 *     item, not six elements, because the grammar says so.
 *  2. failing that, each element on its own, which is what a rest parameter's
 *     arguments need: `1` and `2` are two arguments, and `1 2` is no list.
 *
 * Only when neither reading parses is E605 reported, at the splice AT and
 * naming the first element that fails. */
static bool splice_elems(Sema *s, CtSeqPos pos, Sym name, const CtVal *v, Pos at,
                         NodeVec *out) {
    TokSlice *runs = NULL;
    uint32_t nr = 0, i, lo = 0, hi = 0;
    TokSlice whole;
    NodeList l;
    NodeVec tmp = { 0 };
    /* A token value produced by meta.parse (ISS-218) carries a hygiene origin
       whose span is the whole synthetic text.  Its elements are re-parsed from
       that text here, so the fresh nodes must be stamped with the same origin:
       without it their org is 0, hyg_of sees caller source, and a declaration
       parsed into an item list becomes visible to the caller. */
    OriginId org = (v && v->k == CV_TOKEN && v->as.tok.node) ? v->as.tok.node->org : 0;

    if (v && v->k == CV_TOKBUF && tokbuf_has_fixed_elem(v))
        return tokbuf_elems(s, pos, name, v, at, out);
    if (v && v->k == CV_TOKEN && !v->as.tok.toks.n && v->as.tok.node) {
        NodeList l0;

        if (node_list_of(pos, v->as.tok.node, &l0)) {
            for (i = 0; i < l0.n; i++)
                push_node_as(s, out, l0.v[i]);
            return true;
        }
    }
    if (!val_runs(s, v, &runs, &nr)) {
        splice_error(s, at, pos_cat(pos), 0, name);
        return false;
    }
    if (!nr)
        return true;                    /* empty splice: the caller's empty rule */
    whole = run_concat(s, runs, nr);
    ct_tok_body_range(whole.v, whole.n, &lo, &hi);
    if (hi > lo && list_of_run(s, pos, whole.v + lo, hi - lo, &l) && l.n) {
        for (i = 0; i < l.n; i++)
            push_node_org(s, out, l.v[i], org);
        return true;
    }
    for (i = 0; i < nr; i++) {
        const Node *e = parse_elem(s, pos, runs[i].v, runs[i].n);

        if (!e) {
            splice_error(s, at, pos_cat(pos), (int)i, name);
            free(tmp.v);
            return false;
        }
        push_node_org(s, &tmp, e, org);
    }
    for (i = 0; i < tmp.n; i++)
        push_node_as(s, out, tmp.v[i]);
    free(tmp.v);
    return true;
}

/* Parse a fixed form from text, for the empty rule below: there is no source
 * position to keep because there is no source. */
static const Node *parse_form(Sema *s, const char *text, ParseCat cat) {
    TokVec tv = lex_text(s, text);

    if (!tv.n)
        return NULL;
    return ct_quote_try_toks(s, tv.v, tv.n - 1, cat);
}

/* An empty comma list is legal only where its empty form parses.  The three
 * groups that require an element are handled by `drop` before this. */
static bool empty_form_ok(Sema *s, CtSeqPos pos, Pos at) {
    const Node *root;

    (void)at;
    switch (pos) {
    case CTSEQ_ARGS: root = parse_form(s, "f()", PC_EXPR); break;
    case CTSEQ_ARRAY_ELEMS: root = parse_form(s, "[]", PC_EXPR); break;
    case CTSEQ_TUPLE_ELEMS: root = parse_form(s, "()", PC_EXPR); break;
    case CTSEQ_FIELD_INITS: root = parse_form(s, "S {}", PC_EXPR); break;
    case CTSEQ_ARMS: root = parse_form(s, "match 0 {}", PC_EXPR); break;
    default: return true;
    }
    return root != NULL;
}

CtSeqResult ct_seq_expand(Sema *s, CtSeqPos pos, const CtVal *seq, Pos at, Sym name) {
    CtSeqResult r = { { NULL, 0 }, true, true, false };
    NodeVec out = { 0 };

    if (!s || !seq || (seq->k != CV_TOKEN && !is_seq_kind(seq->k))) {
        r.ok = false;
        r.all_spliced = false;
        return r;
    }
    if (!splice_elems(s, pos, name, seq, at, &out)) {
        r.ok = false;
        goto done;
    }
    if (out.n == 0) {
        if (required_drop(pos))
            r.drop = true;
        else if (!empty_form_ok(s, pos, at))
            r.ok = false;
    }
done:
    r.nodes = freeze(s, &out);
    free(out.v);
    return r;
}

/* ---- the token-run entry points -------------------------------------- */

/* These take the tokens of one list position of a quote template, with a
 * top-level `$name` standing for the elements of its binding.  They are the
 * same re-parse as ct_seq_expand above -- one algorithm, two sources of
 * tokens -- and are what the unit tests of this file exercise. */

static const CtVal *bind_lookup(const CtSpliceBind *b, size_t n, Sym name) {
    for (size_t i = 0; b && i < n; i++)
        if (b[i].name == name)
            return b[i].val;
    return NULL;
}

static void diag_outside(Sema *s, const Token *tk) {
    sema_diag(s, SEV_ERROR, 604, (Pos){ tk->file, tk->lo }, 0,
              "splice `$%s` outside a quote", node_text(s->ast, tk->sym));
}

static void diag_unbound(Sema *s, const Token *tk) {
    sema_diag(s, SEV_ERROR, 604, (Pos){ tk->file, tk->lo }, 0,
              "splice `$%s` is not bound to a parameter or const of the enclosing `comptime fn`",
              node_text(s->ast, tk->sym));
}

/* One `$name` segment/element of a position: the elements of its binding. */
static bool run_splice(Sema *s, CtSeqPos pos, const Token *tk, const CtSpliceBind *binds,
                       size_t nbinds, bool in_quote, NodeVec *out) {
    const CtVal *v;

    if (!in_quote) {
        diag_outside(s, tk);
        return false;
    }
    v = bind_lookup(binds, nbinds, tk->sym);
    if (!v) {
        diag_unbound(s, tk);
        return false;
    }
    return splice_elems(s, pos, tk->sym, v, (Pos){ tk->file, tk->lo }, out);
}

CtSeqResult ct_seq_comma(Sema *s, CtSeqPos pos, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at) {
    CtSeqResult r = { { NULL, 0 }, true, false, false };
    NodeVec out = { 0 };
    uint32_t n = trim_eof(t, nt);
    uint32_t start = 0, nseg = 0, nspl = 0;
    int depth = 0;

    for (uint32_t i = 0; i <= n; i++) {
        bool split = i == n;

        if (!split && t[i].kind == TK_PUNCT) {
            if (t[i].id == P_LPAREN || t[i].id == P_LBRACK || t[i].id == P_LBRACE)
                depth++;
            else if (t[i].id == P_RPAREN || t[i].id == P_RBRACK || t[i].id == P_RBRACE) {
                if (depth > 0)
                    depth--;
            } else if (depth == 0 && t[i].id == P_COMMA) {
                split = true;
            }
        }
        if (!split)
            continue;
        if (i > start) {
            const Token *seg = &t[start];
            uint32_t sn = i - start;

            nseg++;
            if (sn == 1 && seg->kind == TK_SPLICE) {
                if (!run_splice(s, pos, seg, binds, nbinds, in_quote, &out)) {
                    r.ok = false;
                    goto done;
                }
                nspl++;
            } else {
                const Node *e = parse_elem(s, pos, seg, sn);

                if (!e) {
                    splice_error(s, at, pos_cat(pos), -1, 0);
                    r.ok = false;
                    goto done;
                }
                push_node(s, &out, e);
            }
        }
        start = i + 1;
    }

    r.all_spliced = nseg > 0 && nspl == nseg;
    if (out.n == 0 && r.all_spliced) {
        if (required_drop(pos))
            r.drop = true;
        else if (!empty_form_ok(s, pos, at))
            r.ok = false;
    }
done:
    r.nodes = freeze(s, &out);
    free(out.v);
    return r;
}

static void tb_push(TokBuf *b, Token tk) {
    if (b->n == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 16;
        b->v = xrealloc(b->v, b->cap * sizeof *b->v);
    }
    b->v[b->n++] = tk;
}

static void tb_slice(TokBuf *b, const Token *t, uint32_t n) {
    for (uint32_t i = 0; i < n; i++)
        if (t[i].kind != TK_EOF)
            tb_push(b, t[i]);
}

/* A statement sequence has no separator of its own between elements that came
 * from different places: a spliced statement that does not end in `;` would
 * otherwise run into the next one. */
static void tb_stmt_sep(TokBuf *b) {
    Token tk;

    if (b->n && b->v[b->n - 1].kind == TK_PUNCT && b->v[b->n - 1].id == P_SEMI)
        return;
    memset(&tk, 0, sizeof tk);
    tk.kind = TK_PUNCT;
    tk.id = P_SEMI;
    if (b->n) {
        tk.file = b->v[b->n - 1].file;
        tk.lo = tk.hi = b->v[b->n - 1].hi;
    }
    tb_push(b, tk);
}

/* Juxtaposed sequences (items of a `decl` quote, statements of a block).  The
 * splices are expanded into the token run and the run is parsed once, so the
 * grammar decides where one element ends -- the same reading ct_seq_expand
 * makes of a splice's own elements. */
static CtSeqResult seq_juxta(Sema *s, CtSeqPos pos, const Token *t, uint32_t nt,
                             const CtSpliceBind *binds, size_t nbinds,
                             bool in_quote, Pos at) {
    CtSeqResult r = { { NULL, 0 }, true, false, false };
    TokBuf tb = { 0 };
    NodeVec out = { 0 };
    uint32_t n = trim_eof(t, nt);
    bool saw_lit = false, saw_spl = false;
    ParseCat seqcat = pos == CTSEQ_ITEMS ? PC_ITEMS : PC_STMTS;
    const Token *first_spl = NULL;
    int depth = 0;
    const Node *root;
    NodeList l;

    for (uint32_t i = 0; i < n; i++) {
        const Token *tk = &t[i];

        if (tk->kind == TK_SPLICE && depth == 0) {
            const CtVal *v;
            TokSlice *runs;
            uint32_t nr = 0;

            if (!in_quote) {
                diag_outside(s, tk);
                r.ok = false;
                goto done;
            }
            v = bind_lookup(binds, nbinds, tk->sym);
            if (!v) {
                diag_unbound(s, tk);
                r.ok = false;
                goto done;
            }
            saw_spl = true;
            if (!first_spl)
                first_spl = tk;
            if (!val_runs(s, v, &runs, &nr)) {
                splice_error(s, (Pos){ tk->file, tk->lo }, pos_cat(pos), 0, tk->sym);
                r.ok = false;
                goto done;
            }
            for (uint32_t k = 0; k < nr; k++) {
                if (pos == CTSEQ_STMTS)
                    tb_stmt_sep(&tb);
                tb_slice(&tb, runs[k].v, runs[k].n);
            }
            continue;
        }
        if (tk->kind == TK_PUNCT) {
            if (tk->id == P_LPAREN || tk->id == P_LBRACK || tk->id == P_LBRACE)
                depth++;
            else if (tk->id == P_RPAREN || tk->id == P_RBRACK || tk->id == P_RBRACE) {
                if (depth > 0)
                    depth--;
            }
        }
        saw_lit = true;
        tb_slice(&tb, tk, 1);
    }

    root = tb.n ? ct_quote_try_toks(s, tb.v, tb.n, seqcat) : NULL;
    if (!root || root->kind != NK_SEQ) {
        /* The whole run is one parse, so the failure belongs to the splice
         * that contributed tokens: report there, naming it. */
        if (first_spl)
            splice_error(s, (Pos){ first_spl->file, first_spl->lo }, pos_cat(pos), -1,
                         first_spl->sym);
        else
            splice_error(s, at, pos_cat(pos), -1, 0);
        r.ok = false;
        goto done;
    }
    l = root->list;
    for (uint32_t i = 0; i < l.n; i++)
        push_node(s, &out, l.v[i]);
    r.all_spliced = saw_spl && !saw_lit;
    r.nodes = freeze(s, &out);
done:
    free(out.v);
    free(tb.v);
    return r;
}

CtSeqResult ct_seq_items(Sema *s, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at) {
    return seq_juxta(s, CTSEQ_ITEMS, t, nt, binds, nbinds, in_quote, at);
}

CtSeqResult ct_seq_stmts(Sema *s, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at) {
    return seq_juxta(s, CTSEQ_STMTS, t, nt, binds, nbinds, in_quote, at);
}
