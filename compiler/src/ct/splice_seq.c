#include "splice_seq.h"

#include <stdlib.h>
#include <string.h>

#include "sema/sema.h"
#include "strbuf.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

/* Q152 sequence splices.  The two families use different algorithms because
 * their element boundaries differ: a comma list has explicit top-level
 * commas, while a juxtaposed sequence is delimited by the grammar itself and
 * is therefore re-parsed as one run after the splices have been expanded.
 *
 * Every element is parsed through ct_quote_parse_toks (quote.c), so the
 * E605 message and the element index come from one place.  Positions whose
 * element grammar is not itself a ParseCat (generic parameters, constraints,
 * field initialisers, match arms) are parsed inside a one-element synthetic
 * form (`fn f(E)() {}`, `fn f() where E {}`, `S { E }`, `match 0 { E }`) in
 * the category that form has; the element is then extracted. */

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
    return k == CV_SLICE || k == CV_ARRAY || k == CV_TUPLE;
}

static const CtVal *bind_lookup(const CtSpliceBind *b, size_t n, Sym name) {
    for (size_t i = 0; b && i < n; i++)
        if (b[i].name == name)
            return b[i].val;
    return NULL;
}

static ParseCat cat_of(CtSeqPos pos) {
    switch (pos) {
    case CTSEQ_TYPE_ARGS: return PC_TYPE;
    case CTSEQ_PARAMS: case CTSEQ_CONSTRAINTS: case CTSEQ_ITEMS: return PC_ITEM;
    case CTSEQ_STMTS: return PC_STMT;
    default: return PC_EXPR;
    }
}

static bool required_drop(CtSeqPos pos) {
    return pos == CTSEQ_PARAMS || pos == CTSEQ_CONSTRAINTS || pos == CTSEQ_TYPE_ARGS;
}

static void push_node(Sema *s, NodeVec *v, const Node *n) {
    const Node *c;

    if (!n)
        return;
    c = ast_splice_clone(s->ast, n, 0);
    if (v->n == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->v = xrealloc(v->v, v->cap * sizeof *v->v);
    }
    v->v[v->n++] = c;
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

static void toks_text(Sb *b, Sema *s, const Token *t, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        size_t len = 0;
        const char *src;

        if (t[i].kind == TK_EOF)
            continue;
        if (b->n)
            sb_putc(b, ' ');
        src = srcmap_text(s->map, t[i].file, &len);
        if (src && t[i].lo <= t[i].hi && t[i].hi <= len)
            sb_putn(b, src + t[i].lo, t[i].hi - t[i].lo);
    }
}

static const Node *parse_text(Sema *s, const char *src, ParseCat cat, Pos at, int elem) {
    FileId f = srcmap_add(s->map, "<splice-seq>", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);

    if (nerr) {
        ct_quote_error(s, at, cat, elem);
        return NULL;
    }
    return ct_quote_parse_toks(s, tv.v, tv.n, cat, at, elem);
}

static const Node *parse_direct(Sema *s, const Token *t, uint32_t n, ParseCat cat,
                                Pos at, int elem) {
    uint32_t m = trim_eof(t, n);

    if (!m) {
        ct_quote_error(s, at, cat, elem);
        return NULL;
    }
    return ct_quote_parse_toks(s, t, m, cat, at, elem);
}

static const Node *parse_wrapped(Sema *s, const char *pre, const char *post,
                                 const Token *t, uint32_t n, ParseCat cat,
                                 Pos at, int elem) {
    Sb b = { 0 };
    const Node *r;

    sb_init(&b);
    sb_puts(&b, pre);
    toks_text(&b, s, t, n);
    sb_puts(&b, post);
    r = parse_text(s, sb_str(&b), cat, at, elem);
    sb_free(&b);
    return r;
}

static bool wrap_extract(CtSeqPos pos, const Node *root, NodeList *out) {
    switch (pos) {
    case CTSEQ_PARAMS:
        if (root->kind != NK_FN)
            return false;
        *out = root->list;
        return true;
    case CTSEQ_CONSTRAINTS:
        if (root->kind != NK_FN || !root->d || root->d->kind != NK_WHERE)
            return false;
        *out = root->d->list;
        return true;
    case CTSEQ_FIELD_INITS:
        if (root->kind != NK_STRUCT_LIT)
            return false;
        *out = root->list;
        return true;
    case CTSEQ_ARMS:
        if (root->kind != NK_MATCH)
            return false;
        *out = root->list;
        return true;
    default:
        return false;
    }
}

/* Parse one element in its list position.  ELEM is the index within a
 * sequence splice (>= 0) or -1 for a literally written element. */
static bool parse_elem(Sema *s, CtSeqPos pos, const Token *t, uint32_t n,
                       Pos at, int elem, const Node **out) {
    const Node *root;
    NodeList l;

    switch (pos) {
    case CTSEQ_ARGS: case CTSEQ_ARRAY_ELEMS: case CTSEQ_TUPLE_ELEMS:
        root = parse_direct(s, t, n, PC_EXPR, at, elem);
        break;
    case CTSEQ_TYPE_ARGS:
        root = parse_direct(s, t, n, PC_TYPE, at, elem);
        break;
    case CTSEQ_ITEMS:
        root = parse_direct(s, t, n, PC_ITEM, at, elem);
        break;
    case CTSEQ_STMTS:
        root = parse_direct(s, t, n, PC_STMT, at, elem);
        break;
    case CTSEQ_PARAMS:
        root = parse_wrapped(s, "fn f(", ")() {}", t, n, PC_ITEM, at, elem);
        break;
    case CTSEQ_CONSTRAINTS:
        root = parse_wrapped(s, "fn f() where ", " {}", t, n, PC_ITEM, at, elem);
        break;
    case CTSEQ_FIELD_INITS:
        root = parse_wrapped(s, "S { ", " }", t, n, PC_EXPR, at, elem);
        break;
    case CTSEQ_ARMS:
        root = parse_wrapped(s, "match 0 { ", " }", t, n, PC_EXPR, at, elem);
        break;
    default:
        ct_quote_error(s, at, cat_of(pos), elem);
        return false;
    }
    if (!root)
        return false;
    if (pos == CTSEQ_ARGS || pos == CTSEQ_ARRAY_ELEMS || pos == CTSEQ_TUPLE_ELEMS ||
        pos == CTSEQ_TYPE_ARGS || pos == CTSEQ_ITEMS || pos == CTSEQ_STMTS) {
        *out = root;
        return true;
    }
    if (!wrap_extract(pos, root, &l) || l.n != 1) {
        ct_quote_error(s, at, cat_of(pos), elem);
        return false;
    }
    *out = l.v[0];
    return true;
}

/* The tokens of a CV_TOKEN value.  A parsed node without a token slice is
 * re-lexed from its source span. */
static bool val_toks(Sema *s, const CtVal *v, TokSlice *ts) {
    if (!v || v->k != CV_TOKEN)
        return false;
    if (v->as.tok.toks.n) {
        ts->v = v->as.tok.toks.v;
        ts->n = trim_eof(ts->v, v->as.tok.toks.n);
        return ts->n > 0;
    }
    if (v->as.tok.node) {
        const Node *n = v->as.tok.node;
        size_t len = 0;
        const char *src = srcmap_text(s->map, n->span.file, &len);
        FileId f;
        unsigned nerr = 0;
        TokVec tv;

        if (!src || n->span.lo > n->span.hi || n->span.hi > len)
            return false;
        f = srcmap_add(s->map, "<splice-seq>", src + n->span.lo, n->span.hi - n->span.lo);
        tv = lex_file(s->ast, f, &nerr);
        if (nerr)
            return false;
        ts->v = tv.v;
        ts->n = trim_eof(tv.v, tv.n);
        return ts->n > 0;
    }
    return false;
}

static void diag_outside(Sema *s, const Token *tk) {
    sema_diag(s, SEV_ERROR, 604, (Pos){ tk->file, tk->lo }, 0,
              "splice `$%s` outside a quote", node_text(s->ast, tk->sym));
}

static void diag_unbound(Sema *s, const Token *tk) {
    sema_diag(s, SEV_ERROR, 604, (Pos){ tk->file, tk->lo }, 0,
              "splice `$%s` is not bound to a parameter or const of the enclosing `fn @`",
              node_text(s->ast, tk->sym));
}

/* Expand one `$name` element into its bound value.  A sequence value grows
 * to zero or more parsed nodes; any other token value is a single element. */
static bool expand_splice(Sema *s, CtSeqPos pos, const Token *tk,
                          const CtSpliceBind *binds, size_t nbinds, bool in_quote,
                          Pos at, NodeVec *out) {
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
    if (is_seq_kind(v->k)) {
        for (uint32_t i = 0; i < v->as.arr.n; i++) {
            const Node *n;
            TokSlice ts;

            if (!val_toks(s, &v->as.arr.v[i], &ts)) {
                ct_quote_error(s, at, cat_of(pos), (int)i);
                return false;
            }
            if (!parse_elem(s, pos, ts.v, ts.n, at, (int)i, &n))
                return false;
            push_node(s, out, n);
        }
        return true;
    }
    {
        const Node *n;
        TokSlice ts;

        if (!val_toks(s, v, &ts)) {
            ct_quote_error(s, at, cat_of(pos), -1);
            return false;
        }
        if (!parse_elem(s, pos, ts.v, ts.n, at, -1, &n))
            return false;
        push_node(s, out, n);
    }
    return true;
}

/* An empty comma list is legal only where its empty form parses.  The three
 * groups that require an element are handled by `drop` before this. */
static bool empty_form_ok(Sema *s, CtSeqPos pos, Pos at) {
    const Node *root;

    switch (pos) {
    case CTSEQ_ARGS: root = parse_text(s, "f()", PC_EXPR, at, -1); break;
    case CTSEQ_ARRAY_ELEMS: root = parse_text(s, "[]", PC_EXPR, at, -1); break;
    case CTSEQ_TUPLE_ELEMS: root = parse_text(s, "()", PC_EXPR, at, -1); break;
    case CTSEQ_FIELD_INITS: root = parse_text(s, "S {}", PC_EXPR, at, -1); break;
    case CTSEQ_ARMS: root = parse_text(s, "match 0 {}", PC_EXPR, at, -1); break;
    default: return true;
    }
    return root != NULL;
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

        if (!split) {
            const Token *tk = &t[i];

            if (tk->kind == TK_PUNCT) {
                if (tk->id == P_LPAREN || tk->id == P_LBRACK || tk->id == P_LBRACE)
                    depth++;
                else if (tk->id == P_RPAREN || tk->id == P_RBRACK || tk->id == P_RBRACE) {
                    if (depth > 0)
                        depth--;
                } else if (depth == 0 && tk->id == P_COMMA) {
                    split = true;
                }
            }
        }
        if (!split)
            continue;
        if (i > start) {
            const Token *seg = &t[start];
            uint32_t sn = i - start;

            nseg++;
            if (sn == 1 && seg->kind == TK_SPLICE) {
                if (!expand_splice(s, pos, seg, binds, nbinds, in_quote, at, &out)) {
                    r.ok = false;
                    goto done;
                }
                nspl++;
            } else {
                const Node *e;

                if (!parse_elem(s, pos, seg, sn, at, -1, &e)) {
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
    bool first = true;

    for (uint32_t i = 0; i < n; i++) {
        Token tk = t[i];

        if (tk.kind == TK_EOF)
            continue;
        if (first) {
            tk.flags |= TF_SPACE_BEFORE;
            first = false;
        }
        tb_push(b, tk);
    }
}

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

/* Juxtaposed sequences (items of a `decl` quote, statements of a block).
 * Top-level splices are expanded into the token run, then the run is parsed
 * once in the sequence category so the grammar, not this file, decides where
 * one element ends and the next begins. */
static CtSeqResult seq_juxta(Sema *s, CtSeqPos pos, const Token *t, uint32_t nt,
                             const CtSpliceBind *binds, size_t nbinds,
                             bool in_quote, Pos at) {
    CtSeqResult r = { { NULL, 0 }, true, false, false };
    TokBuf tb = { 0 };
    NodeVec out = { 0 };
    uint32_t n = trim_eof(t, nt);
    bool saw_lit = false, saw_spl = false;
    ParseCat cat = pos == CTSEQ_ITEMS ? PC_ITEM : PC_STMT;
    ParseCat seqcat = pos == CTSEQ_ITEMS ? PC_ITEMS : PC_STMTS;
    int depth = 0;
    const Node *root;

    for (uint32_t i = 0; i < n; i++) {
        const Token *tk = &t[i];

        if (tk->kind == TK_SPLICE && depth == 0) {
            const CtVal *v;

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
            if (is_seq_kind(v->k)) {
                for (uint32_t k = 0; k < v->as.arr.n; k++) {
                    TokSlice ts;

                    if (!val_toks(s, &v->as.arr.v[k], &ts)) {
                        ct_quote_error(s, at, cat, (int)k);
                        r.ok = false;
                        goto done;
                    }
                    if (!parse_direct(s, ts.v, ts.n, seqcat, at, (int)k)) {
                        r.ok = false;
                        goto done;
                    }
                    if (pos == CTSEQ_STMTS)
                        tb_stmt_sep(&tb);
                    tb_slice(&tb, ts.v, ts.n);
                }
            } else {
                TokSlice ts;

                if (!val_toks(s, v, &ts)) {
                    ct_quote_error(s, at, cat, -1);
                    r.ok = false;
                    goto done;
                }
                if (!parse_direct(s, ts.v, ts.n, seqcat, at, -1)) {
                    r.ok = false;
                    goto done;
                }
                if (pos == CTSEQ_STMTS)
                    tb_stmt_sep(&tb);
                tb_slice(&tb, ts.v, ts.n);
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

    root = ct_quote_parse_toks(s, tb.v, tb.n, seqcat, at, -1);
    if (!root) {
        r.ok = false;
        goto done;
    }
    for (uint32_t i = 0; i < root->list.n; i++)
        push_node(s, &out, root->list.v[i]);
    r.all_spliced = saw_spl && !saw_lit;
    r.nodes = freeze(s, &out);
done:
    if (r.nodes.v == NULL)
        r.nodes = (NodeList){ NULL, 0 };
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

CtSeqResult ct_seq_expand(Sema *s, CtSeqPos pos, const CtVal *seq, Pos at) {
    CtSeqResult r = { { NULL, 0 }, true, true, false };
    NodeVec out = { 0 };

    if (!s || !seq || !is_seq_kind(seq->k)) {
        r.ok = false;
        r.all_spliced = false;
        return r;
    }
    for (uint32_t i = 0; i < seq->as.arr.n; i++) {
        const Node *n;
        TokSlice ts;

        if (!val_toks(s, &seq->as.arr.v[i], &ts) ||
            !parse_elem(s, pos, ts.v, ts.n, at, (int)i, &n)) {
            r.ok = false;
            goto done;
        }
        push_node(s, &out, n);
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
