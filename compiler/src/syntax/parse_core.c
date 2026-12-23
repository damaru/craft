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
        return t->sym;
    }
    if (t->kind == TK_KW)
        p_fail(p, E_113, t, "'%s' is a reserved word", kw_name((Kw)t->id));
    p_unexpected(p, "an identifier");
}

/* ---- errors ---------------------------------------------------------- */

bool p_should_report(Parser *p) {
    unsigned cap = p->opts->max_errors ? p->opts->max_errors : 50;

    if (p->nerr > 0 && !p->consumed)
        return false;
    if (p->nerr >= cap) {
        if (!p->fatal) {
            if (p->last_diag != DIAG_NONE)
                diag_note(ast_diags(p->ast), p->last_diag, (Pos){ p->file, p_peek(p)->lo },
                          "too many syntax errors");
            p->fatal = 1;
        }
        return false;
    }
    p->last_err_tok = p->i;
    p->nerr++;
    p->consumed = 0;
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
        n.org = p->org;
        p->last_diag = ast_diag(p->ast, SEV_ERROR, code, &n, "%s", msg);
        free(msg);
    }
    if (p->fatal) {
        Recover *top = p->rec;

        while (top && top->up)
            top = top->up;
        if (top)
            longjmp(top->jb, 1);
        abort();
    }
    if (p->rec)
        longjmp(p->rec->jb, 1);
    abort();
}

static const char *token_text(Parser *p, const Token *t, char *buf, size_t n) {
    switch (t->kind) {
    case TK_KW: return kw_name((Kw)t->id);
    case TK_PUNCT: return punct_name((Punct)t->id);
    case TK_EOF: return "end of file";
    case TK_UNDERSCORE: return "_";
    case TK_CHAR:
        snprintf(buf, n, "'%c'", (int)t->val);
        return buf;
    case TK_DURATION:
        snprintf(buf, n, "%llums", (unsigned long long)t->val);
        return buf;
    case TK_STRING:
        return "a string";
    default:
        return node_text(p->ast, t->sym);
    }
}

_Noreturn void p_unexpected(Parser *p, const char *want) {
    const Token *t = p_peek(p);
    char buf[64];

    p_fail(p, E_114, t, "expected %s, found %s", want, token_text(p, t, buf, sizeof buf));
}

void p_check_foreign_word(Parser *p, const Token *t) {
    const char *w;

    if (t->kind == TK_KW) {
        if (t->id == KW_SWITCH)
            p_fail(p, E_109, t, "use 'match', not 'switch'");
        return;
    }
    if (t->kind != TK_IDENT)
        return;
    w = node_text(p->ast, t->sym);
    if (strcmp(w, "let") == 0 || strcmp(w, "impl") == 0 || strcmp(w, "trait") == 0 ||
        strcmp(w, "case") == 0 || strcmp(w, "do") == 0)
        p_fail(p, E_113, t, "'%s' is not a Craft keyword", w);
}

/* ---- nodes ----------------------------------------------------------- */

Node *p_node(Parser *p, NodeKind k, const Token *start) {
    Span sp;
    Node *n;

    sp.file = start ? start->file : p->file;
    sp.lo = start ? start->lo : 0;
    sp.hi = sp.lo;
    n = ast_alloc(p->ast, k, sp);
    n->org = p->org;
    return n;
}

Node *p_node_at(Parser *p, NodeKind k, uint32_t lo) {
    Span sp;
    Node *n;

    sp.file = p->file;
    sp.lo = lo;
    sp.hi = lo;
    n = ast_alloc(p->ast, k, sp);
    n->org = p->org;
    return n;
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

static void check_brackets(Parser *p) {
    const Token *last_open = NULL;
    const Token *stray_close = NULL;

    if (!p->close)
        return;
    for (uint32_t i = 0; i < p->n; i++) {
        const Token *t = &p->t[i];

        if (t->kind != TK_PUNCT)
            continue;
        if ((t->id == P_LPAREN || t->id == P_LBRACK || t->id == P_LBRACE) &&
            p->close[i] == UINT32_MAX)
            last_open = t;
        if ((t->id == P_RPAREN || t->id == P_RBRACK || t->id == P_RBRACE) &&
            p->close[i] == UINT32_MAX && !stray_close)
            stray_close = t;
    }
    if (last_open)
        p_fail(p, E_104, last_open, "unbalanced '%s'", punct_name((Punct)last_open->id));
    if (stray_close)
        p_fail(p, E_104, stray_close, "unbalanced '%s'", punct_name((Punct)stray_close->id));
}

static void free_parser(Parser *p) {
    free((void *)p->close);
}

/* `pragma(dynamic)` is a file pragma (§3.1, Q101): the parser has to know it
 * before it parses the first item, because it decides whether `list[` and
 * `map{` are literals. The pragma only reaches HirUnit.dynamic in sema, so
 * the parser reads the leading token run itself. `pragma` is contextual, so
 * the test is on the identifier text; a `pragma(...)` with other arguments or
 * a non-pragma first item ends the scan. */
static bool file_pragma_dynamic(Parser *p) {
    uint32_t i = 0;
    bool dyn = false;

    if (!p->t || p->n == 0)
        return false;
    while (i + 5 < p->n) {
        const Token *w = &p->t[i];
        const Token *a = &p->t[i + 2];

        if (w->kind != TK_IDENT || w->sym != ast_words(p->ast)->pragma)
            break;
        if (p->t[i + 1].kind != TK_PUNCT || p->t[i + 1].id != P_LPAREN)
            break;
        if (a->kind != TK_IDENT || p->t[i + 3].kind != TK_PUNCT ||
            p->t[i + 3].id != P_RPAREN)
            break;
        if (strcmp(node_text(p->ast, a->sym), "dynamic") == 0)
            dyn = true;
        i += 4;
        if (i < p->n && p->t[i].kind == TK_PUNCT && p->t[i].id == P_SEMI)
            i++;
    }
    return dyn;
}

/* ---- entry points ---------------------------------------------------- */

static const ParseOpts no_opts;

const Node *parse_file(Ast *ast, FileId f, const ParseOpts *o) {
    Parser p;
    unsigned nerr = 0;
    TokVec tv;
    Recover top;
    Node *file;

    if (!o)
        o = &no_opts;
    memset(&p, 0, sizeof p);
    p.ast = ast;
    p.tmp = arena_new();
    p.opts = o;
    p.file = f;
    p.dynamic = o->dynamic;
    p.last_diag = DIAG_NONE;
    tv = lex_file(ast, f, &nerr);
    p.t = tv.v;
    p.n = tv.n;
    if (nerr > 0) {
        arena_free(p.tmp);
        return NULL;
    }
    build_close(&p);
    if (file_pragma_dynamic(&p))
        p.dynamic = 1;

    p_rec_push(&p, &top, SYNC_ITEM, UINT32_MAX);
    if (setjmp(top.jb) != 0) {
        p_rec_pop(&p, &top);
        free_parser(&p);
        arena_free(p.tmp);
        return NULL;
    }
    check_brackets(&p);
    file = (Node *)p_file(&p);
    p_rec_pop(&p, &top);
    free_parser(&p);
    arena_free(p.tmp);
    /* The contract in parser.h: NULL after reporting every syntax error. A
       partially recovered tree carries NK_ERROR nodes, and a caller that
       walks it reports cascading nonsense about code that was never parsed
       (SY-C2: `import util;` produced E114 and then E200 "unresolved name
       'util'" because sema read the partial tree). */
    if (p.nerr > 0)
        return NULL;
    return file;
}

const Node *parse_buffer(Ast *ast, const char *path, const char *text, size_t len, const ParseOpts *o) {
    FileId f = srcmap_add(ast_srcmap(ast), path, text, len);

    return parse_file(ast, f, o);
}

/* One element of a Q152 list position. The categories that name a whole
 * list (PC_PARAMS, PC_CONSTRAINTS, PC_ARMS) are handled by their own arms in
 * parse_cat because each element there consumes more than one token and some
 * carry their own separator. */
static const Node *list_elem(Parser *p, ParseCat cat) {
    switch (cat) {
    case PC_ARGS:
        return p_arg_term(p);
    case PC_TYPE_ARGS:
        return p_type_arg(p);
    case PC_FIELD_INITS: {
        const Token *t = p_peek(p);
        Node *f = p_node(p, NK_FIELD_INIT, t);

        if (t->kind == TK_SPLICE)
            f->b = p_splice(p);
        else
            f->name = p_ident(p);
        p_expect(p, P_COLON);
        f->a = p_expr(p);
        return p_end(p, f);
    }
    case PC_ARRAY_ELEMS:
    case PC_TUPLE_ELEMS:
        return p_expr(p);
    default:
        p_fail(p, E_114, p_peek(p), "parser not implemented for this category");
    }
}

static const Node *seq_node(Parser *p, const Token *start, NodeList list) {
    Node *n = p_node(p, NK_SEQ, start);

    n->list = list;
    return p_end(p, n);
}

/* A comma-separated list of list_elem readings: `a, b, c`, with an optional
 * trailing comma. The list may be empty. */
static const Node *parse_list(Parser *p, ParseCat cat) {
    const Token *t = p_peek(p);
    NodeBuf elems = { 0 };

    while (p_peek(p)->kind != TK_EOF) {
        uint32_t start = p->i;

        p_buf_push(p, &elems, list_elem(p, cat));
        if (p->i == start)
            break;
        if (!p_accept(p, P_COMMA))
            break;
    }
    return seq_node(p, t, p_freeze(p, &elems));
}

static const Node *parse_cat(Parser *p, ParseCat cat) {
    switch (cat) {
    case PC_FILE:
        return p_file(p);
    case PC_ITEM:
        return p_item(p);
    case PC_EXPR:
        return p_expr(p);
    case PC_TYPE:
        return p_type(p);
    case PC_STMT: {
        /* A statement reading takes the whole token run: a quote body that
           holds several statements (`-> stmt` at statement position) used to
           yield the first one and drop the rest without a word. One statement
           stays that statement; several become an NK_SEQ, which is what the
           statement position builds (ct/expand_call.c build_stmts). */
        const Token *t = p_peek(p);
        NodeBuf stmts = { 0 };

        for (;;) {
            uint32_t start = p->i;
            const Node *st = p_stmt(p);

            if (st)
                p_buf_push(p, &stmts, st);
            if (p->i == start || p_peek(p)->kind == TK_EOF)
                break;
        }
        if (stmts.n == 1)
            return stmts.v[0];
        return seq_node(p, t, p_freeze(p, &stmts));
    }
    case PC_PARAMS:
        return seq_node(p, p_peek(p), p_param_list(p));
    case PC_CONSTRAINTS: {
        const Token *t = p_peek(p);
        NodeBuf cs = { 0 };

        while (p_peek(p)->kind != TK_EOF) {
            p_buf_push(p, &cs, p_constraint(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
        return seq_node(p, t, p_freeze(p, &cs));
    }
    case PC_ARMS: {
        const Token *t = p_peek(p);
        NodeBuf arms = { 0 };

        while (p_peek(p)->kind != TK_EOF)
            p_buf_push(p, &arms, p_arm(p));
        return seq_node(p, t, p_freeze(p, &arms));
    }
    case PC_ARGS:
    case PC_TYPE_ARGS:
    case PC_FIELD_INITS:
    case PC_ARRAY_ELEMS:
    case PC_TUPLE_ELEMS:
        return parse_list(p, cat);
    case PC_ITEMS: {
        const Token *t = p_peek(p);
        Node *n = p_node(p, NK_SEQ, t);
        NodeBuf items = { 0 };

        while (p_peek(p)->kind != TK_EOF) {
            uint32_t start = p->i;
            const Node *it = p_item(p);

            if (p->i == start)
                p_take(p);
            if (it)
                p_buf_push(p, &items, it);
        }
        n->list = p_freeze(p, &items);
        return p_end(p, n);
    }
    case PC_STMTS: {
        const Token *t = p_peek(p);
        Node *n = p_node(p, NK_SEQ, t);
        NodeBuf stmts = { 0 };

        while (p_peek(p)->kind != TK_EOF) {
            uint32_t start = p->i;
            const Node *st = p_stmt(p);

            if (p->i == start)
                p_take(p);
            if (st)
                p_buf_push(p, &stmts, st);
        }
        n->list = p_freeze(p, &stmts);
        return p_end(p, n);
    }
    case PC_BLOCK:
        return p_block(p);
    case PC_PATTERN:
        return p_pattern(p);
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

    if (!o)
        o = &no_opts;
    memset(&p, 0, sizeof p);
    p.ast = ast;
    p.tmp = arena_new();
    p.opts = o;
    p.org = org;
    p.splices = o->splices;
    p.dynamic = o->dynamic;
    p.last_diag = DIAG_NONE;
    if (!v)
        n = 0;
    if (n == 0 || v[n - 1].kind != TK_EOF) {
        Token *copy = arena_alloc(p.tmp, ((size_t)n + 1) * sizeof *copy);

        if (n)
            memcpy(copy, v, n * sizeof *copy);
        memset(&copy[n], 0, sizeof copy[n]);
        copy[n].kind = TK_EOF;
        copy[n].file = n ? v[0].file : 0;
        copy[n].lo = copy[n].hi = n ? v[n - 1].hi : 0;
        p.t = copy;
        p.n = n + 1;
    } else {
        p.t = v;
        p.n = n;
    }
    p.file = p.t[0].file;
    build_close(&p);

    p_rec_push(&p, &top, SYNC_ITEM, UINT32_MAX);
    if (setjmp(top.jb) != 0) {
        p_rec_pop(&p, &top);
        free_parser(&p);
        arena_free(p.tmp);
        return NULL;
    }
    check_brackets(&p);
    out = parse_cat(&p, cat);
    /* parse_tokens reads a token stream, not a file, so nothing else checks
       that the reading took the whole input: without this test `1 2` parsed
       as the expression `1` and the second element vanished (callers such as
       splice_seq.c had to re-test the span themselves). */
    if (out && p_peek(&p)->kind != TK_EOF)
        p_unexpected(&p, "end of input");
    p_rec_pop(&p, &top);
    free_parser(&p);
    arena_free(p.tmp);
    if (p.nerr > 0)
        return NULL;
    return out;
}
