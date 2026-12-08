#include "parser_state.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "lexer.h"

/* ---- cursor ---------------------------------------------------------- */

const Token *p_peek(Parser *p) {
    return &p->t[p->i < p->n ? p->i : p->n - 1];
}

const Token *p_peekn(Parser *p, uint32_t k) {
    uint32_t j = p->i + k;

    if (j >= p->n)
        j = p->n - 1;
    return &p->t[j];
}

const Token *p_take(Parser *p) {
    const Token *t = p_peek(p);

    if (t->kind != TK_EOF) {
        p->i++;
        p->consumed = 1;
    }
    return t;
}

const Token *p_prev(Parser *p) {
    return &p->t[p->i ? p->i - 1 : 0];
}

bool p_at(Parser *p, Punct id) {
    const Token *t = p_peek(p);

    return t->kind == TK_PUNCT && t->id == (uint8_t)id;
}

bool p_at_kw(Parser *p, Kw id) {
    const Token *t = p_peek(p);

    return t->kind == TK_KW && t->id == (uint8_t)id;
}

bool p_at_word(Parser *p, Sym word) {
    const Token *t = p_peek(p);

    return t->kind == TK_IDENT && t->sym == word;
}

bool p_accept(Parser *p, Punct id) {
    if (!p_at(p, id))
        return false;
    p_take(p);
    return true;
}

bool p_accept_kw(Parser *p, Kw id) {
    if (!p_at_kw(p, id))
        return false;
    p_take(p);
    return true;
}

const Token *p_expect(Parser *p, Punct id) {
    if (!p_at(p, id))
        p_unexpected(p, punct_name(id));
    return p_take(p);
}

const Token *p_expect_kw(Parser *p, Kw id) {
    if (!p_at_kw(p, id))
        p_unexpected(p, kw_name(id));
    return p_take(p);
}

Sym p_ident(Parser *p) {
    const Token *t = p_peek(p);

    if (t->kind == TK_IDENT) {
        p_take(p);
        p_check_foreign_word(p, t);
        return t->sym;
    }
    if (t->kind == TK_KW)
        p_fail(p, E_113, t, "'%s' is a reserved word", kw_name((Kw)t->id));
    p_unexpected(p, "an identifier");
}

/* ---- errors ---------------------------------------------------------- */

bool p_should_report(Parser *p) {
    if (p->nerr > 0 && p->last_err_tok == p->i)
        return false;
    if (p->opts->max_errors && p->nerr >= p->opts->max_errors)
        return false;
    p->last_err_tok = p->i;
    p->nerr++;
    return true;
}

_Noreturn void p_fail(Parser *p, unsigned code, const Token *at, const char *fmt, ...) {
    if (p_should_report(p)) {
        Node n;
        va_list ap, cp;
        int len;
        char *msg;

        va_start(ap, fmt);
        va_copy(cp, ap);
        len = vsnprintf(NULL, 0, fmt, cp);
        va_end(cp);
        if (len < 0)
            len = 0;
        msg = xmalloc((size_t)len + 1);
        msg[0] = 0;
        vsnprintf(msg, (size_t)len + 1, fmt, ap);
        va_end(ap);

        memset(&n, 0, sizeof n);
        n.span.file = at->file;
        n.span.lo = at->lo;
        n.span.hi = at->hi;
        ast_diag(p->ast, SEV_ERROR, code, &n, "%s", msg);
        free(msg);
    }
    if (p->rec)
        longjmp(p->rec->jb, 1);
    abort();
}

_Noreturn void p_unexpected(Parser *p, const char *want) {
    const Token *t = p_peek(p);
    const char *seen;

    switch (t->kind) {
    case TK_KW: seen = kw_name((Kw)t->id); break;
    case TK_PUNCT: seen = punct_name((Punct)t->id); break;
    case TK_EOF: seen = "end of file"; break;
    default: seen = node_text(p->ast, t->sym); break;
    }
    p_fail(p, E_114, t, "expected %s, found %s", want, seen);
}

void p_check_foreign_word(Parser *p, const Token *t) {
    const char *w = node_text(p->ast, t->sym);

    if (strcmp(w, "let") == 0 || strcmp(w, "impl") == 0 || strcmp(w, "trait") == 0 ||
        strcmp(w, "case") == 0)
        p_fail(p, E_113, t, "'%s' is not a SafeC keyword", w);
    if (strcmp(w, "switch") == 0)
        p_fail(p, E_109, t, "use 'match', not 'switch'");
}

/* ---- nodes ----------------------------------------------------------- */

Node *p_node(Parser *p, NodeKind k, const Token *start) {
    Span sp;

    sp.file = p->file;
    sp.lo = start ? start->lo : 0;
    sp.hi = sp.lo;
    return ast_alloc(p->ast, k, sp);
}

Node *p_node_at(Parser *p, NodeKind k, uint32_t lo) {
    Span sp;

    sp.file = p->file;
    sp.lo = lo;
    sp.hi = lo;
    return ast_alloc(p->ast, k, sp);
}

const Node *p_end(Parser *p, Node *n) {
    n->span.hi = p_prev(p)->hi;
    return n;
}

void p_buf_push(Parser *p, NodeBuf *b, const Node *n) {
    if (b->n == b->cap) {
        uint32_t cap = b->cap ? b->cap * 2 : 8;
        const Node **v = arena_alloc(p->tmp, cap * sizeof *v);

        if (b->n)
            memcpy(v, b->v, b->n * sizeof *v);
        b->v = v;
        b->cap = cap;
    }
    b->v[b->n++] = n;
}

NodeList p_freeze(Parser *p, NodeBuf *b) {
    NodeList nl = { NULL, 0 };

    if (b->n) {
        const Node **v = arena_alloc(ast_arena(p->ast), b->n * sizeof *v);

        memcpy(v, b->v, b->n * sizeof *v);
        nl.v = v;
        nl.n = b->n;
    }
    return nl;
}

void p_enter(Parser *p) {
    if (++p->depth > 256)
        p_fail(p, E_114, p_peek(p), "expression nested too deeply");
}

void p_leave(Parser *p) {
    if (p->depth)
        p->depth--;
}

/* ---- bracket partners ------------------------------------------------ */

static void build_close(Parser *p) {
    uint32_t *stack = xmalloc((p->n ? p->n : 1) * sizeof *stack);
    uint32_t sp = 0;
    uint32_t *close = xmalloc((p->n ? p->n : 1) * sizeof *close);

    for (uint32_t i = 0; i < p->n; i++)
        close[i] = UINT32_MAX;
    for (uint32_t i = 0; i < p->n; i++) {
        const Token *t = &p->t[i];
        Punct want = P_NONE;

        if (t->kind != TK_PUNCT)
            continue;
        switch ((Punct)t->id) {
        case P_LPAREN: stack[sp++] = i; break;
        case P_LBRACK: stack[sp++] = i; break;
        case P_LBRACE: stack[sp++] = i; break;
        case P_RPAREN: want = P_LPAREN; break;
        case P_RBRACK: want = P_LBRACK; break;
        case P_RBRACE: want = P_LBRACE; break;
        default: break;
        }
        if (want != P_NONE) {
            if (sp && p->t[stack[sp - 1]].id == (uint8_t)want) {
                uint32_t open = stack[--sp];

                close[open] = i;
                close[i] = open;
            } else {
                close[i] = UINT32_MAX;
            }
        }
    }
    free(stack);
    p->close = close;
}

static void free_parser(Parser *p) {
    free((void *)p->close);
}

/* ---- entry points ---------------------------------------------------- */

static bool all_eof(Parser *p) {
    return p->i >= p->n || p->t[p->i].kind == TK_EOF;
}

const Node *parse_file(Ast *ast, FileId f, const ParseOpts *o) {
    Parser p;
    unsigned nerr = 0;
    TokVec tv;
    Recover top;
    Node *file;

    memset(&p, 0, sizeof p);
    p.ast = ast;
    p.tmp = arena_new();
    p.opts = o;
    p.file = f;
    tv = lex_file(ast, f, &nerr);
    p.t = tv.v;
    p.n = tv.n;
    build_close(&p);

    p_rec_push(&p, &top, SYNC_ITEM, UINT32_MAX);
    if (setjmp(top.jb) != 0) {
        p_rec_pop(&p, &top);
        free_parser(&p);
        arena_free(p.tmp);
        return NULL;
    }
    file = p_node(&p, NK_FILE, &p.t[0]);
    if (!all_eof(&p)) {
        /* Items land with parse_item.c (B34); until then a non-empty file is
         * reported rather than silently accepted. */
        p_fail(&p, E_114, p_peek(&p), "parser not implemented");
    }
    file->span.hi = p.t[p.n - 1].lo;
    p_rec_pop(&p, &top);
    free_parser(&p);
    arena_free(p.tmp);
    return file;
}

const Node *parse_buffer(Ast *ast, const char *path, const char *text, size_t len, const ParseOpts *o) {
    FileId f = srcmap_add(ast_srcmap(ast), path, text, len);

    return parse_file(ast, f, o);
}

static const Node *parse_cat(Parser *p, ParseCat cat) {
    switch (cat) {
    case PC_EXPR:
        return p_expr(p);
    case PC_TYPE:
        return p_type(p);
    case PC_IDENT: {
        const Token *t = p_peek(p);
        Node *n;

        if (t->kind != TK_IDENT)
            p_unexpected(p, "an identifier");
        p_take(p);
        n = p_node(p, NK_IDENT, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        return n;
    }
    default:
        p_fail(p, E_114, p_peek(p), "parser not implemented for this category");
    }
}

const Node *parse_tokens(Ast *ast, const Token *v, uint32_t n, ParseCat cat, OriginId org,
                         const ParseOpts *o) {
    Parser p;
    Recover top;
    const Node *out;
    uint32_t i;

    memset(&p, 0, sizeof p);
    p.ast = ast;
    p.tmp = arena_new();
    p.opts = o;
    p.t = v;
    p.n = n;
    p.org = org;
    p.splices = o->splices;
    if (n == 0) {
        static const Token eof = { 0 };
        p.t = &eof;
        p.n = 1;
    }
    build_close(&p);

    p_rec_push(&p, &top, SYNC_ITEM, UINT32_MAX);
    if (setjmp(top.jb) != 0) {
        p_rec_pop(&p, &top);
        free_parser(&p);
        arena_free(p.tmp);
        (void)i;
        return NULL;
    }
    out = parse_cat(&p, cat);
    p_rec_pop(&p, &top);
    free_parser(&p);
    arena_free(p.tmp);
    return out;
}
