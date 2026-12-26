#include "token_int.h"

#include <string.h>

typedef struct { const char *p; size_t n; } Spelling;

static uint32_t trim_eof(const Token *v, uint32_t n) {
    while (n && v[n - 1].kind == TK_EOF)
        n--;
    return n;
}

static bool is_opener(const Token *t, uint8_t *close) {
    if (t->kind != TK_PUNCT)
        return false;
    switch ((Punct)t->id) {
    case P_LPAREN: *close = P_RPAREN; return true;
    case P_LBRACK: *close = P_RBRACK; return true;
    case P_LBRACE: *close = P_RBRACE; return true;
    default: return false;
    }
}

static bool is_closer(uint8_t id) {
    return id == P_RPAREN || id == P_RBRACK || id == P_RBRACE;
}

/* Index of the closer matching the opener at I, or UINT32_MAX when unbalanced. */
static uint32_t match_group(const Token *v, uint32_t i, uint32_t n) {
    uint8_t stack[64], close;
    uint32_t depth = 0, j;

    if (i >= n || !is_opener(&v[i], &close))
        return UINT32_MAX;
    stack[depth++] = close;
    for (j = i + 1; j < n; j++) {
        uint8_t nc;

        if (is_opener(&v[j], &nc)) {
            if (depth < sizeof stack)
                stack[depth] = nc;
            depth++;
        } else if (v[j].kind == TK_PUNCT && is_closer((uint8_t)v[j].id)) {
            if (depth && depth <= sizeof stack && v[j].id == stack[depth - 1]) {
                if (--depth == 0)
                    return j;
            } else if (depth) {
                if (--depth == 0)
                    return j;
            }
        }
    }
    return UINT32_MAX;
}

/* One top-level token-tree element starting at I: a whole group or one token. */
static uint32_t elem_end(const Token *v, uint32_t i, uint32_t n) {
    uint8_t close;
    uint32_t j;

    if (is_opener(&v[i], &close)) {
        j = match_group(v, i, n);
        if (j != UINT32_MAX)
            return j + 1;
    }
    return i + 1;
}

/* Range of the elements: a value that is one delimited group yields its body. */
void ct_tok_body_range(const Token *v, uint32_t n, uint32_t *lo, uint32_t *hi) {
    uint32_t a = 0, b = n;
    uint8_t close;

    if (b - a >= 2 && is_opener(&v[a], &close) && match_group(v, a, b) == b - 1) {
        a++;
        b--;
    }
    *lo = a;
    *hi = b;
}

static int leaf_kind(const Token *t) {
    switch ((TokKind)t->kind) {
    case TK_IDENT:
    case TK_UNDERSCORE:
    case TK_SPLICE:
        return CTK_IDENT;
    case TK_KW:
        if (t->id == KW_TRUE || t->id == KW_FALSE || t->id == KW_NULL)
            return CTK_LITERAL;
        return CTK_KEYWORD;
    case TK_INT:
    case TK_FLOAT:
    case TK_DURATION:
    case TK_CHAR:
    case TK_STRING:
    case TK_FSTRING:
        return CTK_LITERAL;
    case TK_PUNCT:
        return CTK_PUNCT;
    case TK_EOF:
        break;
    }
    return CTK_GROUP;
}

CtVal *ct_tok_new(CtCtx *cx, const Node *node, TokSlice t, int cat, uint32_t hyg, Pos pos) {
    CtVal *v;

    if (!cx)
        return NULL;
    v = ctv_new(cx, CV_TOKEN);
    v->as.tok.node = node;
    v->as.tok.toks = t;
    v->as.tok.cat = cat;
    v->as.tok.hyg = hyg;
    v->as.tok.pos = pos;
    return v;
}

int ct_arg_cat(const Node *arg) {
    const Node *n = arg && arg->kind == NK_TYPE_ARG ? arg->a : arg;

    if (!n)
        return PC_EXPR;
    if (n->kind == NK_IDENT)
        return PC_IDENT;                  /* a name fits every category */
    if (n->kind == NK_BLOCK && !(n->flags & NF_PAREN))
        return PC_BLOCK;                  /* a block literal is an expression */
    return PC_EXPR;
}

bool ct_tok_is(const CtVal *v) {
    return v && v->k == CV_TOKEN;
}

int ct_tok_cat(const CtVal *v) {
    return ct_tok_is(v) ? v->as.tok.cat : -1;
}

int ct_tok_lexkind(const CtVal *v) {
    uint32_t n;

    if (!ct_tok_is(v))
        return TK_EOF;
    n = trim_eof(v->as.tok.toks.v, v->as.tok.toks.n);
    return n == 1 ? v->as.tok.toks.v[0].kind : TK_EOF;
}

int ct_tok_kind(const CtVal *v) {
    const Node *node;
    uint32_t n;

    if (!ct_tok_is(v))
        return CTK_GROUP;
    n = trim_eof(v->as.tok.toks.v, v->as.tok.toks.n);
    if (n == 1)
        return leaf_kind(&v->as.tok.toks.v[0]);
    if (n == 0)
        return CTK_GROUP;
    node = v->as.tok.node;
    if (!node)
        return CTK_GROUP;
    if (node->kind == NK_TOKTREE || node->kind == NK_SEQ)
        return CTK_GROUP;
    if (node->kind == NK_BLOCK && v->as.tok.cat == PC_BLOCK)
        return CTK_BLOCK;
    if (v->as.tok.cat == PC_EXPR && (node->flags & NF_PAREN))
        return CTK_GROUP;
    switch (v->as.tok.cat) {
    case PC_EXPR: return CTK_EXPR;
    case PC_STMT:
    case PC_STMTS: return CTK_STMT;
    case PC_ITEM:
    case PC_ITEMS: return CTK_DECL;
    case PC_TYPE: return CTK_TYPE;
    case PC_PATTERN: return CTK_PATTERN;
    case PC_BLOCK: return CTK_BLOCK;
    default: return CTK_GROUP;
    }
}

typedef struct { uint32_t want, seen; const Node *hit; } KidScan;

static void kid_count(const Node *c, const char *slot, void *ud) {
    (void)c;
    (void)slot;
    (*(uint32_t *)ud)++;
}

static void kid_pick(const Node *c, const char *slot, void *ud) {
    KidScan *k = ud;

    (void)slot;
    if (!c)
        return;
    if (k->seen++ == k->want)
        k->hit = c;
}

/* A syntax argument whose token run was not kept (a parsed expression) still
 * has its AST children; §5.8's "immediate sub-nodes in source order". A
 * quote carries its token run, so it uses the token path even for one token. */
static bool ast_body(const CtVal *v) {
    const Node *n = v->as.tok.node;

    return !v->as.tok.toks.v && n && n->kind != NK_TOKTREE && n->kind != NK_SEQ;
}

static bool tok_group(const CtVal *v) {
    const Node *n = v->as.tok.node;

    return v->as.tok.toks.v && n && (n->kind == NK_QUOTE || n->kind == NK_TOKTREE);
}

uint32_t ct_tok_nchild(const CtVal *v) {
    const Token *toks;
    uint32_t n, lo, hi, i, count = 0;

    if (!ct_tok_is(v))
        return 0;
    toks = v->as.tok.toks.v;
    n = trim_eof(toks, v->as.tok.toks.n);
    if (n <= 1 && !tok_group(v)) {
        if (ast_body(v))
            ast_children(v->as.tok.node, kid_count, &count);
        return count;
    }
    ct_tok_body_range(toks, n, &lo, &hi);
    for (i = lo; i < hi; i = elem_end(toks, i, hi))
        count++;
    return count;
}

CtVal *ct_tok_child(CtCtx *cx, const CtVal *v, uint32_t idx) {
    const Token *toks;
    uint32_t n, lo, hi, i, start, end, k = 0;

    if (!ct_tok_is(v))
        return NULL;
    toks = v->as.tok.toks.v;
    n = trim_eof(toks, v->as.tok.toks.n);
    if (n <= 1 && !tok_group(v)) {
        KidScan sc = { idx, 0, NULL };

        if (!ast_body(v))
            return NULL;
        ast_children(v->as.tok.node, kid_pick, &sc);
        if (!sc.hit)
            return NULL;
        {
            CtVal *c = ct_tok_new(cx, sc.hit, (TokSlice){ NULL, 0 }, v->as.tok.cat,
                                  v->as.tok.hyg, node_pos(sc.hit));

            if (c)
                c->as.tok.scope = v->as.tok.scope;
            return c;
        }
    }
    ct_tok_body_range(toks, n, &lo, &hi);
    for (i = lo; i < hi; i = elem_end(toks, i, hi)) {
        start = i;
        end = elem_end(toks, i, hi);
        if (k++ == idx) {
            Pos pos = { toks[start].file, toks[start].lo };
            CtVal *c = ct_tok_new(cx, NULL, (TokSlice){ toks + start, end - start },
                                  v->as.tok.cat, v->as.tok.hyg, pos);

            if (c)
                c->as.tok.scope = v->as.tok.scope;   /* a child is the parent's syntax */
            return c;
        }
    }
    return NULL;
}

static Spelling sp_of(const Ast *ast, const Token *t) {
    Spelling s;

    if (ast && t->file) {
        size_t len = 0;
        const char *txt = srcmap_text(ast_srcmap(ast), t->file, &len);

        if (txt && t->lo <= t->hi && t->hi <= len) {
            s.p = txt + t->lo;
            s.n = t->hi - t->lo;
            return s;
        }
    }
    s.p = "";
    s.n = 0;
    switch ((TokKind)t->kind) {
    case TK_KW: s.p = kw_name((Kw)t->id); break;
    case TK_PUNCT: s.p = punct_name((Punct)t->id); break;
    case TK_UNDERSCORE: s.p = "_"; break;
    case TK_EOF: return s;
    default: s.p = node_text(ast, t->sym); break;
    }
    s.n = strlen(s.p);
    return s;
}

static bool wordish(uint8_t k) {
    return k == TK_IDENT || k == TK_KW || k == TK_UNDERSCORE || k == TK_SPLICE ||
           k == TK_INT || k == TK_FLOAT || k == TK_DURATION;
}

/* True when the two spellings would lex as something other than the two tokens. */
static bool glue_unsafe(const Ast *ast, const Token *prev, const Token *cur) {
    Spelling a = sp_of(ast, prev), b = sp_of(ast, cur);
    char buf[24];

    if (wordish(prev->kind) && wordish(cur->kind))
        return true;
    if (prev->kind == TK_IDENT && cur->kind == TK_STRING && a.n == 1 && a.p[0] == 'r')
        return true;
    if (prev->kind == TK_PUNCT && cur->kind == TK_PUNCT) {
        size_t best = 0;

        if (a.n + b.n >= sizeof buf)
            return true;
        memcpy(buf, a.p, a.n);
        memcpy(buf + a.n, b.p, b.n);
        if (a.n + b.n >= 2 && buf[0] == '/' && (buf[1] == '/' || buf[1] == '*'))
            return true;
#define X(e, s) \
        if (a.n + b.n >= sizeof s - 1 && memcmp(buf, s, sizeof s - 1) == 0 && \
            sizeof s - 1 > best) \
            best = sizeof s - 1;
        PUNCTS(X)
#undef X
        return best > a.n;
    }
    if (prev->kind == TK_INT || prev->kind == TK_FLOAT) {
        if (cur->kind == TK_PUNCT && b.n && b.p[0] == '.')
            return true;
    }
    if (prev->kind == TK_PUNCT && (cur->kind == TK_INT || cur->kind == TK_FLOAT)) {
        if (a.n && a.p[a.n - 1] == '.')
            return true;
    }
    return false;
}

void ct_tok_text(Sb *out, const Ast *ast, const CtVal *v) {
    const Token *toks, *prev = NULL;
    uint32_t n, i;
    bool first = true;

    if (!out || !ct_tok_is(v))
        return;
    toks = v->as.tok.toks.v;
    n = trim_eof(toks, v->as.tok.toks.n);
    if (n == 0) {
        const Node *node = v->as.tok.node;

        if (node && ast && node->span.file) {
            size_t len = 0;
            const char *txt = srcmap_text(ast_srcmap(ast), node->span.file, &len);

            if (txt && node->span.hi <= len)
                sb_putn(out, txt + node->span.lo, node->span.hi - node->span.lo);
        }
        return;
    }
    for (i = 0; i < n; i++) {
        const Token *t = &toks[i];
        Spelling s = sp_of(ast, t);

        if (!first && ((t->flags & TF_SPACE_BEFORE) || glue_unsafe(ast, prev, t)))
            sb_putc(out, ' ');
        sb_putn(out, s.p, s.n);
        prev = t;
        first = false;
    }
}
