#include "ct_int.h"
#include "splice_seq.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "syntax/lexer.h"

/* Instantiate a parsed quote template: every NK_SPLICE is replaced by the
 * value bound to its name, and the template is cloned with a fresh origin.
 * ast_splice_subst does both, so a template used twice never shares nodes.
 * The category check happens here first, before the substitution, because
 * ast_splice_subst substitutes by name only and would leave an unknown or
 * mistyped splice in the output. */

/* Fuel: this file has no CtCtx -- it is called from the expansion driver
 * (expand_call.c), which charges one step per node of the tree
 * ct_splice_instantiate returns (charge_expansion). The work here is linear
 * in that tree (scan, parse, clone), so the charge covers it; adding a second
 * charge on the same nodes would double-count. */

typedef struct Slot {
    Sym name;
    const CtVal *val;
    ParseCat want;
    const Node *node;
    NodeList list;
    bool bound;                  /* node or list holds the value already */
    /* Q167: `$xs[i]` names element I of a sequence-valued binding. The slot
       still holds the slice in `val`; bind_value picks the element out. The
       slot's name is synthesised ("xs[0]") so it cannot collide with the
       plain `$xs` slot for the whole sequence. */
    bool indexed;
    int64_t index;
} Slot;

typedef struct Scan {
    Sema *s;
    const CtSpliceEnv *env;
    const CtSpliceBind *binds;
    size_t nbinds;
    Slot *slots;
    size_t n, cap;
} Scan;

static int cat_class(ParseCat c) {
    switch (c) {
    case PC_EXPR: return 1;
    case PC_TYPE: return 2;
    case PC_ITEM: case PC_ITEMS: return 3;
    case PC_STMT: case PC_STMTS: case PC_BLOCK: return 4;
    case PC_PATTERN: return 5;
    case PC_IDENT: return 6;
    default: return 0;
    }
}

static const char *cat_desc(ParseCat c) {
    switch (cat_class(c)) {
    case 1: return "an expression";
    case 2: return "a type";
    case 3: return "an item";
    case 4: return "a statement";
    case 5: return "a pattern";
    case 6: return "an identifier";
    default: return "another syntax category";
    }
}

static bool is_seq_cat(int c) {
    switch ((ParseCat)c) {
    case PC_ITEMS: case PC_STMTS: case PC_BLOCK: case PC_PARAMS: case PC_ARGS:
    case PC_TYPE_ARGS: case PC_CONSTRAINTS: case PC_FIELD_INITS: case PC_ARRAY_ELEMS:
    case PC_TUPLE_ELEMS: case PC_ARMS: return true;
    default: return false;
    }
}

static ParseCat elem_cat(ParseCat c) {
    switch (c) {
    case PC_ITEMS: return PC_ITEM;
    case PC_STMTS: case PC_BLOCK: return PC_STMT;
    case PC_TYPE_ARGS: return PC_TYPE;
    default: return PC_EXPR;
    }
}

static ParseCat val_cat(const CtVal *v) {
    switch (v->k) {
    case CV_TOKEN: return (ParseCat)v->as.tok.cat;
    case CV_TYPE: return PC_TYPE;
    case CV_INT: case CV_BOOL: case CV_CHAR: case CV_STR: return PC_EXPR;
    default: return (ParseCat)0;
    }
}

static bool cat_ok(const CtVal *v, ParseCat want) {
    int w = cat_class(want), c;

    if (!w)
        return true;
    if (v && v->k == CV_TYPE && want == PC_EXPR)
        return true;
    if (v->k == CV_TOKEN) {
        ParseCat vc = (ParseCat)v->as.tok.cat;

        if (vc == PC_IDENT)
            return true;                  /* an identifier fits every category */
        if (vc == PC_BLOCK && want == PC_EXPR)
            return true;                  /* a block literal is an expression */
    }
    c = cat_class(val_cat(v));
    return !c || w == c;
}

/* Whether a value classified as HAVE may land in a WANT position. The same
   rules as cat_ok, for a value whose category is the one its *first* landing
   position gave it (a `token` off a quote carries no category of its own). */
static bool cat_fits_cat(ParseCat have, ParseCat want) {
    if (!have || !want)
        return true;
    if (have == PC_IDENT)
        return true;                      /* an identifier fits every category */
    if (have == PC_BLOCK && want == PC_EXPR)
        return true;                      /* a block literal is an expression */
    return cat_class(have) == cat_class(want);
}

static bool is_type_kind(NodeKind k) {
    switch (k) {
    case NK_PATH: case NK_TY_APP: case NK_TY_PREFIX: case NK_TY_ARRAY: case NK_TY_SLICE:
    case NK_TY_TUPLE: case NK_TY_FN: case NK_TY_RESULT: case NK_TY_HOLE: case NK_TY_TYPEOF:
    case NK_LIFETIME: case NK_DYN_BOUND: return true;
    default: return false;
    }
}

/* Category of the node in slot 0..6 of P (0..4 = a..e, 5 = list, 6 = list2). */
static ParseCat child_cat(const Node *p, int slot, ParseCat ctx) {
    switch (p->kind) {
    case NK_TY_APP: return PC_TYPE;
    case NK_TY_ARRAY: return slot == 0 ? PC_EXPR : PC_TYPE;
    case NK_TY_TYPEOF: return PC_EXPR;
    case NK_SIZEOF: case NK_ALIGNOF: return PC_TYPE;
    case NK_CONST: case NK_VAR: return slot == 0 ? PC_TYPE : PC_EXPR;
    case NK_FIELD: return PC_TYPE;
    case NK_PARAM: return slot == 0 ? PC_TYPE : PC_EXPR;
    case NK_TYPE_ARG: return PC_TYPE;
    case NK_GPARAM: return slot == 0 ? PC_TYPE : PC_EXPR;
    case NK_CAST: return slot == 1 ? PC_TYPE : PC_EXPR;
    case NK_LET: return slot == 0 ? PC_PATTERN : slot == 1 ? PC_TYPE : PC_EXPR;
    case NK_IF: case NK_WHILE: return slot == 0 ? PC_EXPR : PC_BLOCK;
    case NK_FOR_IN: return slot == 1 ? PC_BLOCK : PC_EXPR;
    case NK_FOR_C: return slot == 3 ? PC_BLOCK : PC_EXPR;
    case NK_BLOCK: return slot == 0 ? PC_EXPR : PC_STMT;
    case NK_FILE: return slot == 0 ? PC_ITEMS : PC_ITEM;
    /* CM-H5: the type and pattern slots these seven kinds carry, which the
     * fall-through below could only answer as "an expression". A splice into
     * one of them was therefore classified (and category-checked) as an
     * expression: `fn f -> $t`, `type A = $t`, `enum E: $t`, `(x) -> $t`,
     * `forall(x: $t,...)`, the pattern of a match arm, and an enum variant's
     * payload list. The slot map is AST_KINDS' (ast.h): a fn's result is
     * slot 1 (its slot 0 is the method head), a type alias' type is slot 1, an
     * enum's underlying type is slot 2, a closure's result is slot 0, a
     * quantifier's domain is slot 0, an arm's pattern is slot 0 and a
     * variant's payload is list slot 5. (The language still refuses `$x`
     * written in a type or pattern position -- the parser only builds an
     * NK_SPLICE from p_primary -- so today these entries are what a template
     * would need once it does; see the carry note in the batch report.) */
    case NK_FN: return slot == 1 ? PC_TYPE : PC_EXPR;
    case NK_TYPE_ALIAS: return slot == 1 ? PC_TYPE : PC_EXPR;
    case NK_ENUM: return slot == 2 ? PC_TYPE : PC_EXPR;
    case NK_CLOSURE: return slot == 0 ? PC_TYPE : PC_EXPR;
    case NK_QUANT: return slot == 0 ? PC_TYPE : PC_EXPR;
    case NK_ARM: return slot == 0 ? PC_PATTERN : PC_EXPR;
    case NK_DOT: return slot == 1 ? PC_IDENT : PC_EXPR;
    case NK_FIELD_INIT: return slot == 1 ? PC_IDENT : PC_EXPR;
    case NK_STRUCT_LIT: return slot == 0 ? PC_TYPE : PC_EXPR;
    default: break;
    }
    if (is_type_kind(p->kind))
        return PC_TYPE;
    return ctx == PC_TYPE ? PC_TYPE : PC_EXPR;
}

/* Category of an element of P's list slot (5) or list2 slot (6). */
static ParseCat list_cat(const Node *p, int slot, ParseCat ctx) {
    switch (p->kind) {
    case NK_SEQ: return elem_cat(ctx);
    case NK_FILE: return PC_ITEM;
    case NK_BLOCK: return PC_STMT;
    case NK_TY_APP: case NK_TY_TUPLE: case NK_TY_FN: return PC_TYPE;
    case NK_SATISFY: return slot == 5 ? PC_TYPE : PC_EXPR;
    case NK_GENERICS: return PC_PARAMS;
    case NK_CALL: case NK_ARRAY_LIT: case NK_TUPLE: return PC_EXPR;
    /* CM-H5: an enum variant's payload is a list of types. */
    case NK_VARIANT: return PC_TYPE;
    default: break;
    }
    return slot == 6 && ctx == PC_TYPE ? PC_TYPE : PC_EXPR;
}

static const Node *parse_toks(Sema *s, TokSlice ts, ParseCat cat, OriginId org) {
    ParseOpts po;
    uint32_t n = ts.n;

    while (n && ts.v[n - 1].kind == TK_EOF)
        n--;
    if (!n)
        return NULL;
    memset(&po, 0, sizeof po);
    return parse_tokens(s->ast, ts.v, n, cat, org, &po);
}

static const Node *parse_source(Sema *s, const char *text, ParseCat cat) {
    FileId f = srcmap_add(s->map, "<splice>", text, strlen(text));
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);

    if (nerr)
        return NULL;
    return parse_toks(s, (TokSlice){ tv.v, tv.n }, cat, 0);
}

static const Node *literal_node(Sema *s, const CtVal *v) {
    char buf[64];

    switch (v->k) {
    case CV_INT:
        if (v->sgn)
            snprintf(buf, sizeof buf, "%lld", (long long)v->as.i);
        else
            snprintf(buf, sizeof buf, "%llu", (unsigned long long)v->as.u);
        return parse_source(s, buf, PC_EXPR);
    case CV_BOOL:
        return parse_source(s, v->as.b ? "true" : "false", PC_EXPR);
    case CV_STR: {
        Sb b = { 0 };
        const Node *n;

        sb_init(&b);
        sb_putc(&b, '"');
        for (size_t i = 0; i < v->as.s.n; i++) {
            unsigned char ch = (unsigned char)v->as.s.p[i];

            switch (ch) {
            case '"': sb_puts(&b, "\\\""); break;
            case '\\': sb_puts(&b, "\\\\"); break;
            case '\n': sb_puts(&b, "\\n"); break;
            case '\t': sb_puts(&b, "\\t"); break;
            case '\r': sb_puts(&b, "\\r"); break;
            default:
                if (ch < 0x20 || ch == 0x7f)
                    sb_printf(&b, "\\x%02x", ch);
                else
                    sb_putc(&b, (char)ch);
            }
        }
        sb_putc(&b, '"');
        n = parse_source(s, sb_str(&b), PC_EXPR);
        sb_free(&b);
        return n;
    }
    default:
        return NULL;
    }
}

static bool bind_value(Scan *sc, Slot *sl, ParseCat want) {
    const CtVal *v = sl->val;
    const char *name = node_text(sc->s->ast, sl->name);

    switch (v->k) {
    /* Q167 (b): a rest parameter, or any `[]token` const, is a
       CV_SLICE. `$xs[i]` in an element position splices the i-th element
       (scan_indexed_splice carries the index on the slot); `$xs` alone in an
       element position is not a sequence position, so it stays E604 and now
       says how to splice one element. The element is the same CV_TOKEN the
       `[]token` holds, so it binds exactly as `$x` does. */
    case CV_SLICE:
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_TOKBUF:
        if (!sl->indexed) {
            sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                      "splice `$%s` binds a sequence value, which cannot be "
                      "spliced as one element; write `$%s[i]` for one element "
                      "or use `$%s` in a sequence position",
                      name, name, name);
            return false;
        }
        if (sl->index < 0 || (size_t)sl->index >= ctv_seq_len(v)) {
            sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                      "splice `$%s` is out of range (length %zu)",
                      name, ctv_seq_len(v));
            return false;
        }
        v = ctv_seq_at(v, (size_t)sl->index);
        if (!v || v->k != CV_TOKEN) {
            sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                      "splice `$%s` holds a %s value, not a token",
                      name, v ? ctv_kind_name(v->k) : "void");
            return false;
        }
        /* fall through -- the element is a token value */
    case CV_TOKEN: {
        ParseCat vc = (ParseCat)v->as.tok.cat;
        const Node *n = v->as.tok.node;

        if (!n || n->kind == NK_QUOTE || n->kind == NK_TOKTREE) {
            ParseCat pc = vc && !is_seq_cat(vc) ? vc : want;
            TokSlice ts = v->as.tok.toks;
            uint32_t tn = ts.n;

            while (tn && ts.v[tn - 1].kind == TK_EOF)
                tn--;
            /* A single identifier from an untyped token is equally valid as
               an expression and as a binder; parse it as the identifier so
               the same node can land in both positions. */
            if (!vc && tn == 1 && ts.v[0].kind == TK_IDENT &&
                (want == PC_EXPR || want == PC_IDENT))
                pc = PC_IDENT;
            n = parse_toks(sc->s, v->as.tok.toks, pc,
                           v->as.tok.org ? v->as.tok.org : sc->env->org);
            if (!n) {
                sema_diag(sc->s, SEV_ERROR, 604, v->as.tok.pos, 0,
                          "splice `$%s` has no parsed syntax", name);
                return false;
            }
        }
        if (is_seq_cat((int)vc) && n->kind == NK_SEQ)
            sl->list = n->list;
        else
            sl->node = n;
        return true;
    }
    case CV_TYPE: {
        const Node *n = v->as.ty ? v->as.ty->ast : NULL;

        if (want == PC_EXPR && v->as.ty && v->as.ty->def && v->as.ty->def->name) {
            n = parse_source(sc->s, node_text(sc->s->ast, v->as.ty->def->name), PC_EXPR);
        } else {
            if (n && !is_type_kind(n->kind))
                n = NULL;               /* re-parse a bare name as a type path */
            if (!n && v->as.ty && v->as.ty->def && v->as.ty->def->name)
                n = parse_source(sc->s, node_text(sc->s->ast, v->as.ty->def->name), PC_TYPE);
        }
        if (!n && v->as.ty && v->as.ty->ty) {
            Tc *tcp = tc_for_sema(sc->s);
            char buf[256];

            if (tcp && tcp->tctx && ty_str_buf(tcp->tctx, v->as.ty->ty, buf, sizeof buf) > 0 &&
                buf[0] != '?')
                n = parse_source(sc->s, buf, want == PC_EXPR ? PC_EXPR : PC_TYPE);
        }
        if (!n) {
            sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                      "splice `$%s` names a type with no written form", name);
            return false;
        }
        sl->node = n;
        return true;
    }
    case CV_INT: case CV_BOOL: case CV_STR: {
        const Node *n = literal_node(sc->s, v);

        if (!n) {
            sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                      "splice `$%s` cannot be written as syntax", name);
            return false;
        }
        sl->node = n;
        return true;
    }
    default:
        sema_diag(sc->s, SEV_ERROR, 604, sc->env->call, 0,
                  "splice `$%s` binds a %s value, which cannot be spliced",
                  name, ctv_kind_name(v->k));
        return false;
    }
}

static Slot *find_slot(Scan *sc, Sym name) {
    for (size_t i = 0; i < sc->n; i++)
        if (sc->slots[i].name == name)
            return &sc->slots[i];
    return NULL;
}

static Slot *add_slot(Scan *sc) {
    if (sc->n == sc->cap) {
        sc->cap *= 2;
        sc->slots = xrealloc(sc->slots, sc->cap * sizeof *sc->slots);
    }
    memset(&sc->slots[sc->n], 0, sizeof sc->slots[sc->n]);
    return &sc->slots[sc->n++];
}

static const CtVal *env_bind(const Scan *sc, Sym name) {
    for (size_t i = 0; sc->binds && i < sc->nbinds; i++)
        if (sc->binds[i].name == name)
            return sc->binds[i].val;
    return NULL;
}

/* A sequence-valued binding in a list position stands for zero or more
 * elements. */
static bool is_seq_val(const CtVal *v) {
    return v && (v->k == CV_SLICE || v->k == CV_ARRAY || v->k == CV_TUPLE ||
                 v->k == CV_TOKBUF);
}

/* List position of slot 5 of P, or -1 when the slot is not a list the
 * sequence machinery knows. Slots 0..4 and list2 are never lists of
 * elements a splice may grow. */
static int seq_pos(const Node *p, int slot, ParseCat ctx) {
    if (slot != 5)
        return -1;
    switch (p->kind) {
    case NK_CALL: return CTSEQ_ARGS;
    case NK_TY_APP: case NK_TY_TUPLE: case NK_TY_FN: return CTSEQ_TYPE_ARGS;
    case NK_FN: return CTSEQ_PARAMS;
    case NK_WHERE: return CTSEQ_CONSTRAINTS;
    case NK_GENERICS: return CTSEQ_PARAMS;
    case NK_STRUCT_LIT: return CTSEQ_FIELD_INITS;
    case NK_ARRAY_LIT: return CTSEQ_ARRAY_ELEMS;
    case NK_TUPLE: return CTSEQ_TUPLE_ELEMS;
    case NK_MATCH: return CTSEQ_ARMS;
    case NK_BLOCK: return CTSEQ_STMTS;
    case NK_SEQ: return ctx == PC_STMTS || ctx == PC_BLOCK ? CTSEQ_STMTS : CTSEQ_ITEMS;
    default: return -1;
    }
}

/* A value spliced in a list position: ct_seq_expand re-parses its tokens in
 * the grammar of POS (Option B) -- a geometry the list position alone knows.
 * A single token value arrives here too: `$decl` of a quote in item position
 * is that quote's items, not an expression, and the splice is where that is
 * decided. */
static bool bind_list(Scan *sc, Slot *sl, int pos, const Node *n) {
    Pos at = node_pos(n);
    const CtVal *v = sl->val;
    CtSeqResult r;

    if (v && v->k == CV_SLICE && sc->env->call.file)
        at = sc->env->call;
    else if (v && v->k == CV_TOKBUF && v->as.tokbuf.n > 0 &&
             v->as.tokbuf.v[0] && v->as.tokbuf.v[0]->k == CV_TOKEN)
        at = v->as.tokbuf.v[0]->as.tok.pos;
    r = ct_seq_expand(sc->s, (CtSeqPos)pos, sl->val, at, sl->name);
    if (!r.ok)
        return false;
    sl->list = r.nodes;
    sl->bound = true;
    return true;
}

/* The integer index of an indexed splice `$name[I]` (Q167). I is an integer
 * written in the quote, or a compile-time integer binding spliced there:
 * bind_idents turns a body const name into a splice (CV_INT), so `$xs[i]`
 * with `const i: usize = 1` is NK_INDEX(base=Splice xs, index=Splice i). */
static bool splice_index(const Scan *sc, const Node *idx, int64_t *out) {
    if (!idx)
        return false;
    if (idx->kind == NK_INT && idx->val <= (uint64_t)INT64_MAX) {
        *out = (int64_t)idx->val;
        return true;
    }
    if (idx->kind == NK_SPLICE) {
        const CtVal *v = env_bind(sc, idx->name);

        if (v && v->k == CV_INT) {
            *out = v->as.i;
            return true;
        }
    }
    return false;
}

static bool scan_node(Scan *sc, const Node *n, ParseCat ctx);

static bool scan_splice(Scan *sc, const Node *n, ParseCat ctx, int listpos) {
    const char *name = node_text(sc->s->ast, n->name);
    Slot *sl = find_slot(sc, n->name);

    if (!sc->env->in_quote) {
        sema_diag(sc->s, SEV_ERROR, 604, node_pos(n), 0,
                  "splice `$%s` outside a quote", name);
        return false;
    }
    if (!sl) {
        const CtVal *v = env_bind(sc, n->name);

        if (!v) {
            sema_diag(sc->s, SEV_ERROR, 604, node_pos(n), 0,
                      "splice `$%s` is not bound to a parameter or const of the enclosing `comptime fn`",
                      name);
            return false;
        }
        sl = add_slot(sc);
        sl->name = n->name;
        sl->val = v;
        sl->want = ctx;
    }
    /* Option B: a list position re-parses the value in its own grammar, so the
     * category stamped on the value by the quote (or the argument) it came
     * from is not consulted. A stamp is lossy -- `1 + 2` is both an
     * expression and a statement, and PC_IDENT fits every category -- while
     * the position knows exactly which grammar it needs. Everywhere else the
     * stamp still decides, and a mismatch is E604. */
    if (listpos >= 0 && (is_seq_val(sl->val) || sl->val->k == CV_TOKEN)) {
        /* The same list spliced a second time in another list position is the
         * same list: nothing to re-derive, the substitution clones it. */
        if (sl->bound)
            return true;
        return bind_list(sc, sl, listpos, n);
    }
    /* Every other position takes one node. A splice that already landed in a
     * list position is a *sequence* here, and the substitution would silently
     * take its first element and drop the rest; a value that landed as one
     * node is checked again against this position's category, because the
     * first position only proves that *it* accepted the fragment (CM-H4). */
    if (sl->bound) {
        uint32_t nel = sl->list.n ? sl->list.n : (sl->node ? 1u : 0u);
        ParseCat have;

        if (nel != 1) {
            sema_diag(sc->s, SEV_ERROR, 604, node_pos(n), 0,
                      "splice `$%s` holds %u elements but this position takes one",
                      name, nel);
            return false;
        }
        /* A `token` off a quote carries no category of its own: it took the
           one its first landing position asked for, and a second position
           must agree with that one. */
        have = val_cat(sl->val);
        if (have == 0 && sl->node && sl->node->kind == NK_IDENT)
            have = PC_IDENT;
        if (have == 0)
            have = sl->want;
        if (!cat_fits_cat(have, ctx)) {
            sema_diag(sc->s, SEV_ERROR, 604, node_pos(n), 0,
                      "splice `$%s` landed in %s position and cannot be spliced "
                      "a second time as %s",
                      name, cat_desc(have), cat_desc(ctx));
            return false;
        }
    }
    if (!cat_ok(sl->val, ctx)) {
        sema_diag(sc->s, SEV_ERROR, 604, node_pos(n), 0,
                  "splice `$%s` expects %s but the binding is %s",
                  name, cat_desc(ctx), cat_desc(val_cat(sl->val)));
        return false;
    }
    if (sl->bound)
        return true;
    if (!bind_value(sc, sl, ctx))
        return false;
    sl->bound = true;
    return true;
}

/* Q167 (b): a rest parameter is "spliced with the sequence splices of
 * Q152 (`$name` in a sequence position) or element by element". The parser
 * reads `$xs[0]` as an index of a splice (NK_INDEX whose base is NK_SPLICE),
 * so the whole-slice binding used to be spliced in element position and
 * failed with E604 "binds a slice value". When the base names a sequence
 * value (a rest parameter's `[]token`, or any `[]token` const), the node is
 * rewritten in place to a splice of a synthesised slot for element I, which
 * bind_value turns into that element's token. A CV_TOKEN binding
 * (`xs: token`) keeps its old reading: `$xs[0]` substitutes the token and
 * leaves the index applied to it (g_foreach.craft). */
static bool scan_indexed_splice(Scan *sc, Node *n, ParseCat ctx) {
    Sym base = n->a->name;
    const CtVal *v = env_bind(sc, base);
    const char *bn = node_text(sc->s->ast, base);
    Pos at = node_pos(n->a);
    int64_t k;
    char buf[160];
    Sym syn;
    Slot *sl;

    if (!splice_index(sc, n->b, &k)) {
        sema_diag(sc->s, SEV_ERROR, 604, at, 0,
                  "splice `$%s[...]` needs an integer index in the quote", bn);
        return false;
    }
    if (k < 0 || (size_t)k >= ctv_seq_len(v)) {
        sema_diag(sc->s, SEV_ERROR, 604, at, 0,
                  "splice `$%s[%lld]` is out of range (length %zu)",
                  bn, (long long)k, ctv_seq_len(v));
        return false;
    }
    snprintf(buf, sizeof buf, "%s[%lld]", bn, (long long)k);
    syn = intern(sc->s->in, buf, strlen(buf));
    sl = find_slot(sc, syn);
    if (!sl) {
        sl = add_slot(sc);
        sl->name = syn;
        sl->val = v;
        sl->want = ctx;
        sl->indexed = true;
        sl->index = k;
    }
    n->kind = NK_SPLICE;
    n->name = syn;
    n->a = NULL;
    n->b = NULL;
    return scan_splice(sc, n, ctx, -1);
}

static bool scan_node(Scan *sc, const Node *n, ParseCat ctx) {
    const Node *kids[5];

    if (!n)
        return true;
    if (n->kind == NK_SPLICE)
        return scan_splice(sc, n, ctx, -1);
    if (n->kind == NK_PAT_BIND && n->e && n->e->kind == NK_SPLICE) {
        const CtVal *bv = env_bind(sc, n->e->name);
        ParseCat pc = (bv && bv->k == CV_TOKEN && bv->as.tok.cat == PC_PATTERN)
                          ? PC_PATTERN : PC_IDENT;

        return scan_splice(sc, n->e, pc, -1);
    }
    /* `$xs[i]` on a sequence-valued binding: element I spliced as one node
       (Q167; see scan_indexed_splice). */
    if (n->kind == NK_INDEX && n->a && n->a->kind == NK_SPLICE) {
        const CtVal *v = env_bind(sc, n->a->name);

        if (is_seq_val(v))
            return scan_indexed_splice(sc, (Node *)n, ctx);
    }
    kids[0] = n->a; kids[1] = n->b; kids[2] = n->c; kids[3] = n->d; kids[4] = n->e;
    for (int i = 0; i < 5; i++)
        if (!scan_node(sc, kids[i], child_cat(n, i, ctx)))
            return false;
    for (uint32_t i = 0; i < n->pragmas.n; i++)
        if (!scan_node(sc, n->pragmas.v[i], PC_EXPR))
            return false;
    if (n->list.n) {
        ParseCat ec = list_cat(n, 5, ctx);
        int lp = seq_pos(n, 5, ctx);

        for (uint32_t i = 0; i < n->list.n; i++) {
            const Node *e = n->list.v[i];

            if (e && e->kind == NK_SPLICE) {
                if (!scan_splice(sc, e, ec, lp))
                    return false;
            } else if (e && e->kind == NK_EXPR_STMT && e->a &&
                       e->a->kind == NK_SPLICE && lp >= 0) {
                const CtVal *sv = env_bind(sc, e->a->name);

                if (sv && is_seq_val(sv)) {
                    Node *mut = (Node *)e;
                    Sym nm = e->a->name;

                    mut->kind = NK_SPLICE;
                    mut->name = nm;
                    mut->a = NULL;
                    if (!scan_splice(sc, mut, ec, lp))
                        return false;
                } else if (!scan_node(sc, e, ec)) {
                    return false;
                }
            } else if (!scan_node(sc, e, ec)) {
                return false;
            }
        }
    }
    if (n->list2.n) {
        ParseCat ec = list_cat(n, 6, ctx);

        for (uint32_t i = 0; i < n->list2.n; i++) {
            const Node *e = n->list2.v[i];

            if (e && e->kind == NK_SPLICE) {
                if (!scan_splice(sc, e, ec, -1))
                    return false;
            } else if (!scan_node(sc, e, ec)) {
                return false;
            }
        }
    }
    return true;
}

const Node *ct_splice_instantiate(Sema *s, const Node *tmpl,
                                  const CtSpliceBind *binds, size_t nbinds,
                                  const CtSpliceEnv *env) {
    Scan sc;
    SpliceBind *bs;
    const Node *out;

    if (!s || !tmpl || !env)
        return NULL;
    memset(&sc, 0, sizeof sc);
    sc.s = s;
    sc.env = env;
    sc.binds = binds;
    sc.nbinds = nbinds;
    sc.cap = 8;
    sc.slots = xcalloc(sc.cap, sizeof *sc.slots);
    if (!scan_node(&sc, tmpl, env->cat)) {
        free(sc.slots);
        return NULL;
    }
    bs = xcalloc(sc.n ? sc.n : 1, sizeof *bs);
    for (size_t i = 0; i < sc.n; i++) {
        bs[i].name = sc.slots[i].name;
        bs[i].node = sc.slots[i].node;
        bs[i].list = sc.slots[i].list;
    }
    out = ast_splice_subst(s->ast, tmpl, env->org, bs, sc.n);
    free(bs);
    free(sc.slots);
    return out;
}
