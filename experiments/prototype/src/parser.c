#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ast.h"
#include "lexer.h"
#include "parser.h"

/* Recursive descent, ported production by production from class Parser in
 * spike/safec_spike.py. Syntax errors longjmp back to parse_program. Keywords
 * are plain identifier tokens, as in the spike. */

typedef struct Parser {
    Toks t;
    size_t i;
    Arena *ar;
    Diag *d;
    const char *file;
    int quote;
    jmp_buf jb;
    int depth;
    int nostruct; /* 1 while parsing an if/while/match/for head: `Name {` opens the body */
} Parser;

static Node *expr(Parser *p, int minp);
static Node *type_(Parser *p);
static Node *block(Parser *p);
static Node *stmt(Parser *p);
static Node *item(Parser *p);
static void push_item(Parser *p, NodeList *l, Node *it);

_Noreturn static void failc(Parser *p, int code, int line, const char *fmt, ...)
{
    va_list ap;

    p->d->line = line;
    p->d->code = code;
    va_start(ap, fmt);
    vsnprintf(p->d->msg, sizeof p->d->msg, fmt, ap);
    va_end(ap);
    longjmp(p->jb, 1);
}

#define fail(p, line, ...) failc(p, 114, line, __VA_ARGS__)

_Noreturn static void unexpected(Parser *p, const Tok *t, const char *want)
{
    if (t->kind == TK_EOF)
        fail(p, t->line, "expected %s, got end of file", want);
    fail(p, t->line, "expected %s, got '%.*s'", want, (int)t->len, t->p);
}

static Tok *peek(Parser *p)
{
    return &p->t.v[p->i];
}

static Tok *peek1(Parser *p)
{
    return &p->t.v[p->i + 1 < p->t.n ? p->i + 1 : p->i];
}

static Tok *take(Parser *p)
{
    Tok *t = peek(p);

    if (t->kind != TK_EOF)
        p->i++;
    return t;
}

static int tokis(const Tok *t, const char *s)
{
    size_t n = strlen(s);

    return t->len == n && memcmp(t->p, s, n) == 0;
}

static int accept(Parser *p, const char *s)
{
    if (!tokis(peek(p), s))
        return 0;
    p->i++;
    return 1;
}

static void expect(Parser *p, const char *s)
{
    const Tok *t = peek(p);
    char want[64];

    if (!tokis(t, s)) {
        snprintf(want, sizeof want, "'%s'", s);
        unexpected(p, t, want);
    }
    p->i++;
}

/* A reserved word where a name is needed: E109 for `switch`, else E113 (language.md 15.2). */
_Noreturn static void reserved_fail(Parser *p, const Tok *t)
{
    if (tokis(t, "switch"))
        failc(p, 109, t->line, "'switch' is not SafeC; use 'match' (match x { 1 => { ... } default => { ... } })");
    failc(p, 113, t->line, "reserved word '%.*s' cannot be used as a name", (int)t->len, t->p);
}

static Tok *expect_id(Parser *p)
{
    Tok *t = peek(p);

    if (t->kind != TK_ID)
        unexpected(p, t, "a name");
    if (is_reserved(t))
        reserved_fail(p, t);
    return take(p);
}

/* `let`, `impl`, `trait`, `case` followed by a name or literal, and `do {`, at the start of a
   statement or item are other languages' keywords (language.md 1.4): E113 names the SafeC form. */
static void foreign_word(Parser *p, const Tok *t)
{
    const Tok *n = peek1(p);
    int named = n->kind == TK_ID || n->kind == TK_NUM || n->kind == TK_STR;

    if (t->kind != TK_ID)
        return;
    if (tokis(t, "let") && named)
        failc(p, 113, t->line, "'let' is not SafeC; declare with 'const' (immutable) or 'var' (mutable)");
    if (tokis(t, "impl") && named)
        failc(p, 113, t->line, "'impl' is not SafeC; methods are 'fn Type.name(...)' and requirements are met with 'satisfy'");
    if (tokis(t, "trait") && named)
        failc(p, 113, t->line, "'trait' is not SafeC; write a 'requirement'");
    if (tokis(t, "case") && named)
        failc(p, 113, t->line, "'case' is not SafeC; match arms are 'pattern => { ... }' inside 'match'");
    if (tokis(t, "do") && tokis(n, "{"))
        failc(p, 113, t->line, "'do' is not SafeC; use 'while'");
    if (tokis(t, "switch"))
        reserved_fail(p, t);
}

static char *text(Parser *p, const Tok *t)
{
    return arena_strndup(p->ar, t->p, t->len);
}

static const char *id(Parser *p)
{
    return text(p, expect_id(p));
}

static Node *mk(Parser *p, Kind k, int line)
{
    Node *n = node_new(p->ar, k, line);

    n->file = p->file;
    return n;
}

/* A construct of grammar.md the back end does not model: check_program and the compile-time pass
   reject it with E499 (ast_gate), so it never reaches the VM or lowering. */
static Node *unsupported(Parser *p, const char *what, int line)
{
    Node *n = mk(p, X_UNSUPPORTED, line);

    n->s = what;
    return n;
}

/* Consumes the balanced {...} token tree at the cursor. */
static void skip_tree(Parser *p)
{
    const Tok *open = peek(p);
    int lvl = 0;

    for (;;) {
        const Tok *t = take(p);

        if (t->kind == TK_EOF)
            fail(p, open->line, "unbalanced '{' (no matching '}')");
        if (tokis(t, "{"))
            lvl++;
        else if (tokis(t, "}") && --lvl == 0)
            return;
    }
}

/* ---- types -------------------------------------------------------------- */

static int is_ctor(const Tok *t)
{
    static const char *const names[] = {
        "own", "ptr", "gc", "ref", "mut", "slice", "slice_mut", "array", NULL
    };

    for (int i = 0; names[i]; i++)
        if (tokis(t, names[i]))
            return 1;
    return 0;
}

/* ref, mut, slice and slice_mut take an optional leading lifetime argument. */
static int takes_life(const Tok *t)
{
    return tokis(t, "ref") || tokis(t, "mut") || tokis(t, "slice") || tokis(t, "slice_mut");
}

static Node *ctor_type(Parser *p)
{
    Tok *t = take(p);
    Node *n = mk(p, T_CTOR, t->line);

    n->s = text(p, t);
    if (!tokis(peek(p), "(")) {
        n->a = type_(p);
        return n;
    }
    take(p);
    if (takes_life(t) && peek(p)->kind == TK_ID && tokis(peek1(p), ",")) {
        Tok *lt = take(p);

        n->b = mk(p, T_LIFE, lt->line);
        n->b->s = text(p, lt);
        take(p);
    }
    n->a = type_(p);
    expect(p, ")");
    return n;
}

static Node *type_(Parser *p)
{
    Tok *t = peek(p);
    Node *n;

    if (is_ctor(t))
        return ctor_type(p);
    if (tokis(t, "[")) {
        take(p);
        if (accept(p, "]")) {
            n = mk(p, T_SLICE, t->line);
            n->a = type_(p);
            return n;
        }
        n = mk(p, T_ARRAY, t->line);
        n->a = expr(p, 1);
        expect(p, "]");
        n->b = type_(p);
        return n;
    }
    if (tokis(t, "*"))
        fail(p, t->line, "'*' type is not SafeC; use ptr(T)");
    if (t->kind == TK_ID) {
        if (is_reserved(t))
            reserved_fail(p, t);
        take(p);
        n = mk(p, T_NAME, t->line);
        n->s = text(p, t);
        return n;
    }
    if (t->kind == TK_EOF)
        fail(p, t->line, "bad type near end of file");
    fail(p, t->line, "bad type near '%.*s'", (int)t->len, t->p);
}

/* ---- expressions -------------------------------------------------------- */

/* Called after `[`: a list [e, ...] or an array literal [N]T{e, ...}. */
static Node *list_lit(Parser *p, const Tok *open)
{
    Node *n = mk(p, E_ARRLIT, open->line);
    Node *first = expr(p, 1);

    if (accept(p, "]")) {
        if (peek(p)->kind == TK_ID || is_ctor(peek(p))) {
            Node *at = mk(p, T_ARRAY, open->line);

            at->a = first;
            at->b = type_(p);
            expect(p, "{");
            n->b = at;
            while (!accept(p, "}")) {
                list_push(p->ar, &n->list, expr(p, 1));
                if (!accept(p, ",")) {
                    expect(p, "}");
                    break;
                }
            }
            return n;
        }
        list_push(p->ar, &n->list, first);
        return n;
    }
    list_push(p->ar, &n->list, first);
    while (accept(p, ","))
        list_push(p->ar, &n->list, expr(p, 1));
    expect(p, "]");
    return n;
}

/* Called after `quote`: a quote body is statements, items, or one tail expression. */
static Node *quote_lit(Parser *p, const Tok *q)
{
    Node *e = mk(p, E_QUOTE, q->line);
    Node *b = mk(p, S_BLOCK, q->line);

    expect(p, "{");
    p->quote++;
    while (!accept(p, "}")) {
        const Tok *t = peek(p);

        if (tokis(t, "fn") || tokis(t, "struct") || (tokis(t, "unsafe") && tokis(peek1(p), "fn")))
            list_push(p->ar, &b->list, item(p));
        else
            list_push(p->ar, &b->list, stmt(p));
    }
    p->quote--;
    e->a = b;
    return e;
}

/* At `(` already taken: `(name) => {` starts a block literal. */
static int lambda_ahead(Parser *p)
{
    size_t i = p->i;

    return i + 2 < p->t.n && p->t.v[i].kind == TK_ID && tokis(&p->t.v[i + 1], ")") &&
           tokis(&p->t.v[i + 2], "=>");
}

static Node *lambda_lit(Parser *p, const Tok *open)
{
    Node *e = mk(p, E_LAMBDA, open->line);

    e->s = id(p);
    expect(p, ")");
    expect(p, "=>");
    e->a = block(p);
    return e;
}

static int binprec(const Tok *t)
{
    static const struct {
        const char *op;
        int prec;
    } tbl[] = {
        /* spec 7.1, lowest first: || && comparisons bitwise(& ^ |) shifts(<< >>) + - * / % */
        {"||", 1}, {"&&", 2}, {"==", 3}, {"!=", 3}, {"<", 3}, {"<=", 3},
        {">", 3}, {">=", 3}, {"&", 4}, {"^", 4}, {"|", 4}, {"<<", 5}, {">>", 5},
        {"+", 6}, {"-", 6}, {"*", 7}, {"/", 7}, {"%", 7},
        {NULL, 0}
    };

    for (int i = 0; tbl[i].op; i++)
        if (tokis(t, tbl[i].op))
            return tbl[i].prec;
    return 0;
}

/* `Name { }` or `Name { field: ...`: a struct literal (spec 4.3a). */
static int struct_lit_ahead(Parser *p)
{
    const Tok *f, *c;

    if (!tokis(peek(p), "{") || p->i + 2 >= p->t.n) return 0;
    f = &p->t.v[p->i + 1];
    c = &p->t.v[p->i + 2];
    if (tokis(f, "}")) return 1;
    return f->kind == TK_ID && tokis(c, ":");
}

/* Called after the struct name, at `{`. */
static Node *struct_lit(Parser *p, const Tok *name)
{
    Node *n = mk(p, E_SLIT, name->line);

    n->s = text(p, name);
    expect(p, "{");
    for (;;) {
        Node *fi;

        if (accept(p, "}"))
            break;
        fi = mk(p, E_FINIT, peek(p)->line);
        fi->s = id(p);
        expect(p, ":");
        fi->a = expr(p, 1);
        list_push(p->ar, &n->list, fi);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
    return n;
}

static Node *primary(Parser *p)
{
    Tok *t = take(p);
    Node *e;

    if (tokis(t, "quote") && tokis(peek(p), "{"))
        return quote_lit(p, t);
    if (tokis(t, "$")) {
        if (!p->quote)
            failc(p, 103, t->line, "'$' outside a quote { ... } (splices exist only inside a quote)");
        e = mk(p, E_SPLICE, t->line);
        e->a = mk(p, E_ID, peek(p)->line);
        e->a->s = id(p);
        return e;
    }
    if (tokis(t, "["))
        return list_lit(p, t);
    if (tokis(t, "(") && lambda_ahead(p))
        return lambda_lit(p, t);
    if (t->kind == TK_NUM || t->kind == TK_FLOAT) {
        e = mk(p, E_NUM, t->line);
        e->s = text(p, t);
        return e;
    }
    if (t->kind == TK_CHAR)
        return unsupported(p, "char literal", t->line);
    if (t->kind == TK_DUR)
        return unsupported(p, "duration literal", t->line);
    if (t->kind == TK_STR) {
        e = mk(p, E_STR, t->line);
        e->s = text(p, t);
        return e;
    }
    if (tokis(t, "true") || tokis(t, "false")) {
        e = mk(p, E_BOOL, t->line);
        e->s = tokis(t, "true") ? "1" : "0";
        return e;
    }
    if (tokis(t, "null"))
        return mk(p, E_NULL, t->line);
    if (tokis(t, "(")) {
        int ns = p->nostruct;

        p->nostruct = 0;
        e = expr(p, 1);
        p->nostruct = ns;
        expect(p, ")");
        return e;
    }
    if (is_reserved(t))
        reserved_fail(p, t);
    if (t->kind == TK_ID && !p->nostruct && struct_lit_ahead(p))
        return struct_lit(p, t);
    if (t->kind == TK_ID) {
        e = mk(p, E_ID, t->line);
        e->s = text(p, t);
        return e;
    }
    if (t->kind == TK_EOF)
        fail(p, t->line, "unexpected end of file in expression");
    fail(p, t->line, "unexpected '%.*s' in expression", (int)t->len, t->p);
}

static Node *call(Parser *p, Node *callee)
{
    const Tok *open = take(p);
    Node *n = mk(p, E_CALL, open->line);

    n->a = callee;
    if (callee->kind == E_ID && strcmp(callee->s, "include") == 0 && tokis(peek(p), "<"))
        fail(p, open->line, "include(<file>) is removed: use include(\"file.sc\") for SafeC source; "
             "a C header comes in with cinclude(\"header.h\")");
    if (!accept(p, ")")) {
        list_push(p->ar, &n->list, expr(p, 1));
        while (accept(p, ","))
            list_push(p->ar, &n->list, expr(p, 1));
        expect(p, ")");
    }
    return n;
}

/* Called at `[`: index, `[lo..hi]`, `[lo..=hi]` or `[..hi]`. */
static Node *subscript(Parser *p, Node *base)
{
    const Tok *open = take(p);
    const Tok *op;
    Node *n;
    Node *idx;

    if (accept(p, "..")) {
        n = mk(p, E_SLICE, open->line);
        n->a = base;
        n->s = "..";
        n->c = expr(p, 1);
        expect(p, "]");
        return n;
    }
    idx = expr(p, 1);
    op = peek(p);
    if (tokis(op, "..") || tokis(op, "..=")) {
        take(p);
        n = mk(p, E_SLICE, open->line);
        n->a = base;
        n->b = idx;
        n->s = text(p, op);
        if (!tokis(peek(p), "]"))
            n->c = expr(p, 1);
        expect(p, "]");
        return n;
    }
    expect(p, "]");
    n = mk(p, E_INDEX, open->line);
    n->a = base;
    n->b = idx;
    return n;
}

static Node *postfix(Parser *p)
{
    Node *e = primary(p);

    for (;;) {
        const Tok *t = peek(p);

        if (tokis(t, ".")) {
            Node *d;

            take(p);
            d = mk(p, E_DOT, t->line);
            d->a = e;
            d->s = id(p);
            e = d;
        } else if (tokis(t, "[")) {
            e = subscript(p, e);
        } else if (tokis(t, "(")) {
            e = call(p, e);
        } else {
            return e;
        }
    }
}

#define MAX_NEST 256

static Node *unary_(Parser *p);

/* Every nesting of expressions passes through unary; the limit (S7b) turns deep input into a
   diagnostic instead of a stack overflow. */
static Node *unary(Parser *p)
{
    Node *e;

    if (++p->depth > MAX_NEST)
        fail(p, peek(p)->line, "expression nests too deeply (more than %d levels)", MAX_NEST);
    e = unary_(p);
    p->depth--;
    return e;
}

static Node *unary_(Parser *p)
{
    Tok *t = peek(p);
    Node *e;

    if (tokis(t, "-") || tokis(t, "!") || tokis(t, "~") || tokis(t, "*") || tokis(t, "&") || tokis(t, "^")) {
        take(p);
        e = mk(p, E_UN, t->line);
        e->s = text(p, t);
        e->a = unary(p);
        return e;
    }
    e = postfix(p);
    while (tokis(peek(p), "as")) {
        Tok *at = take(p);
        Node *c = mk(p, E_CAST, at->line);

        c->a = e;
        c->b = type_(p);
        e = c;
    }
    return e;
}

/* Precedence climbing over binprec(); `as` and range operators end the loop. */
static Node *expr(Parser *p, int minp)
{
    Node *lhs = unary(p);

    for (;;) {
        Tok *t = peek(p);
        int prec = binprec(t);
        Node *n;

        if (!prec || prec < minp)
            return lhs;
        take(p);
        n = mk(p, E_BIN, t->line);
        n->s = text(p, t);
        n->a = lhs;
        n->b = expr(p, prec + 1);
        lhs = n;
    }
}

/* ---- statements --------------------------------------------------------- */

static Node *block(Parser *p)
{
    Node *b = mk(p, S_BLOCK, peek(p)->line);

    expect(p, "{");
    while (!accept(p, "}"))
        list_push(p->ar, &b->list, stmt(p));
    return b;
}

static const char *arm_pattern(Parser *p, int neg, const Tok *num)
{
    char *s;

    if (!neg)
        return text(p, num);
    s = arena_alloc(p->ar, num->len + 2);
    s[0] = '-';
    memcpy(s + 1, num->p, num->len);
    s[num->len + 1] = '\0';
    return s;
}

/* A head expression (if, while, match, for bounds): `Name {` there opens the body, not a literal. */
static Node *head_expr(Parser *p)
{
    int ns = p->nostruct;
    Node *e;

    p->nostruct = 1;
    e = expr(p, 1);
    p->nostruct = ns;
    return e;
}

static Node *match_stmt(Parser *p, int line)
{
    Node *n = mk(p, S_MATCH, line);

    n->a = head_expr(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        Node *arm = mk(p, S_ARM, peek(p)->line);

        if (accept(p, "default")) {
            arm->s = "default";
        } else {
            int neg = accept(p, "-");
            const Tok *num = take(p);

            if (num->kind != TK_NUM)
                fail(p, num->line, "match arm needs an integer literal or default");
            arm->s = arm_pattern(p, neg, num);
        }
        expect(p, "=>");
        arm->a = block(p);
        list_push(p->ar, &n->list, arm);
        accept(p, ",");
    }
    return n;
}

static Node *decl_stmt(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, S_DECL, kw->line);
    n->flag = tokis(kw, "var");
    n->s = id(p);
    if (accept(p, ":"))
        n->a = type_(p);
    if (n->a && tokis(peek(p), ";")) {
        n->b = NULL;
    } else {
        expect(p, "=");
        n->b = expr(p, 1);
    }
    expect(p, ";");
    return n;
}

static Node *if_stmt(Parser *p, int line)
{
    Node *n = mk(p, S_IF, line);

    n->a = head_expr(p);
    n->b = block(p);
    if (accept(p, "else")) {
        if (tokis(peek(p), "if")) {
            /* else-if: the nested if is wrapped in a one-statement block */
            Node *w = mk(p, S_BLOCK, peek(p)->line);

            list_push(p->ar, &w->list, stmt(p));
            n->c = w;
        } else {
            n->c = block(p);
        }
    }
    return n;
}

static Node *stmt(Parser *p)
{
    const Tok *t = peek(p);
    Node *n;
    Node *lhs;
    const Tok *op;

    foreign_word(p, t);
    if (tokis(t, "when") && tokis(peek1(p), "(")) {
        take(p);
        n = mk(p, S_WHEN, t->line);
        expect(p, "(");
        n->a = expr(p, 1);
        expect(p, ")");
        n->b = block(p);
        if (accept(p, "else"))
            n->c = block(p);
        return n;
    }
    if (tokis(t, "select") && tokis(peek1(p), "{")) {
        take(p);
        skip_tree(p);
        return unsupported(p, "select", t->line);
    }
    if (tokis(t, "for")) {
        take(p);
        n = mk(p, S_FOR, t->line);
        n->s = id(p);
        expect(p, "in");
        n->a = head_expr(p);
        expect(p, "..");
        n->c = head_expr(p);
        n->b = block(p);
        return n;
    }
    if (tokis(t, "const") || tokis(t, "var"))
        return decl_stmt(p, t);
    if (tokis(t, "return")) {
        take(p);
        n = mk(p, S_RETURN, t->line);
        if (!accept(p, ";")) {
            n->a = expr(p, 1);
            expect(p, ";");
        }
        return n;
    }
    if (tokis(t, "while")) {
        take(p);
        n = mk(p, S_WHILE, t->line);
        n->a = head_expr(p);
        n->b = block(p);
        return n;
    }
    if (tokis(t, "if")) {
        take(p);
        return if_stmt(p, t->line);
    }
    if (tokis(t, "match")) {
        take(p);
        return match_stmt(p, t->line);
    }
    if (tokis(t, "unsafe")) {
        take(p);
        n = mk(p, S_UNSAFE, t->line);
        n->a = block(p);
        return n;
    }
    lhs = expr(p, 1);
    op = peek(p);
    if (tokis(op, "&=") || tokis(op, "|=") || tokis(op, "^=") || tokis(op, "<<=") || tokis(op, ">>=")) {
        take(p);
        expr(p, 1);
        expect(p, ";");
        return unsupported(p, "bitwise compound assignment", t->line);
    }
    if (tokis(op, "=") || tokis(op, "+=") || tokis(op, "-=") || tokis(op, "*=") || tokis(op, "/=") ||
        tokis(op, "%=")) {
        take(p);
        n = mk(p, S_ASSIGN, op->line);
        n->s = text(p, op);
        n->a = lhs;
        n->b = expr(p, 1);
        expect(p, ";");
        return n;
    }
    n = mk(p, S_EXPR, t->line);
    n->a = lhs;
    if (p->quote && tokis(peek(p), "}")) {
        n->flag = 2;
        return n;
    }
    expect(p, ";");
    return n;
}

/* ---- items -------------------------------------------------------------- */

static Node *struct_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_STRUCT, kw->line);
    n->s = id(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        Node *f = mk(p, I_FIELD, peek(p)->line);

        f->s = id(p);
        expect(p, ":");
        f->a = type_(p);
        list_push(p->ar, &n->list, f);
        accept(p, ",");
    }
    return n;
}

static Node *law_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_LAW, kw->line);
    n->s = id(p);
    expect(p, "over");
    n->a = type_(p);
    if (accept(p, "in")) {
        n->c = mk(p, E_SLICE, peek(p)->line);
        n->c->s = "..";
        n->c->b = expr(p, 1);
        expect(p, "..");
        n->c->c = expr(p, 1);
    }
    expect(p, "{");
    n->b = expr(p, 1);
    expect(p, "}");
    return n;
}

static void params(Parser *p, Node *fn)
{
    expect(p, "(");
    if (accept(p, ")"))
        return;
    for (;;) {
        Node *pa;

        if (tokis(peek(p), "...")) {
            /* spec 13.3: `...` follows the fixed parameters; at least one fixed parameter
               is required, as in C. Whether the declaration is extern is checked by fn_item. */
            Tok *dots = take(p);

            if (fn->list.n == 0) {
                fail(p, dots->line, "variadic '...' needs at least one fixed parameter");
            }
            fn->variadic = 1;
            if (tokis(peek(p), ","))
                fail(p, peek(p)->line, "'...' must be the last parameter");
            expect(p, ")");
            return;
        }
        if (fn->variadic)
            fail(p, peek(p)->line, "'...' must be the last parameter");
        pa = mk(p, I_PARAM, peek(p)->line);

        pa->s = id(p);
        expect(p, ":");
        if (tokis(peek(p), "lifetime")) {
            Tok *lt = take(p);

            pa->a = mk(p, T_LIFETIME, lt->line);
        } else {
            pa->a = type_(p);
        }
        list_push(p->ar, &fn->list, pa);
        if (!accept(p, ","))
            break;
    }
    expect(p, ")");
}

static Node *items_block(Parser *p)
{
    Node *b = mk(p, I_PROGRAM, peek(p)->line);

    expect(p, "{");
    while (!accept(p, "}"))
        push_item(p, &b->list, item(p));
    return b;
}

/* A function declaration, with a body (SafeC function) or without one (foreign, I_EXTERN). In an
 * extern block (in_extern) every function is unsafe to call and has no body (spec 13.3). */
static Node *fn_decl(Parser *p, int in_extern)
{
    const Tok *start = peek(p);
    Node *n = mk(p, I_FN, start->line);

    n->flag = accept(p, "unsafe") || in_extern;
    expect(p, "fn");
    if (accept(p, "@"))
        n->ct = 1;
    n->s = id(p);
    params(p, n);
    expect(p, "->");
    n->a = type_(p);
    if (accept(p, ";")) {
        if (n->variadic && !n->flag)
            fail(p, start->line, "'...' is allowed only in an unsafe foreign declaration; "
                 "SafeC functions cannot be variadic (spec Q40)");
        n->kind = I_EXTERN;
        return n;
    }
    if (in_extern)
        fail(p, start->line, "a function in an extern block has no body; it is declared with ';' (spec 13.3)");
    if (n->variadic)
        fail(p, start->line, "'...' is allowed only in a foreign declaration (no body)");
    n->b = block(p);
    return n;
}

static Node *fn_item(Parser *p)
{
    return fn_decl(p, 0);
}

/* `extern [ "abi" ] { fn ...; ... }` (spec 13.3): the only grouping form for foreign functions.
 * Returned as an I_PROGRAM of I_EXTERN items; push_item splices them into the enclosing list. */
static Node *extern_block(Parser *p)
{
    Node *g = mk(p, I_PROGRAM, peek(p)->line);

    take(p);
    if (peek(p)->kind == TK_STR)
        take(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        if (!tokis(peek(p), "fn") && !tokis(peek(p), "unsafe"))
            unexpected(p, peek(p), "'fn' in an extern block");
        list_push(p->ar, &g->list, fn_decl(p, 1));
    }
    return g;
}

static void push_item(Parser *p, NodeList *l, Node *it)
{
    if (it->kind != I_PROGRAM) {
        list_push(p->ar, l, it);
        return;
    }
    for (int k = 0; k < it->list.n; k++)
        list_push(p->ar, l, it->list.v[k]);
}

static Node *item(Parser *p)
{
    const Tok *t = peek(p);
    Node *n;

    foreign_word(p, t);
    if (tokis(t, "when") && tokis(peek1(p), "(")) {
        take(p);
        n = mk(p, I_WHEN, t->line);
        expect(p, "(");
        n->a = expr(p, 1);
        expect(p, ")");
        n->b = items_block(p);
        if (accept(p, "else"))
            n->c = items_block(p);
        return n;
    }
    if (t->kind == TK_ID && tokis(peek1(p), "(")) {
        n = mk(p, I_CALL, t->line);
        n->a = expr(p, 1);
        if (n->a->kind != E_CALL)
            fail(p, t->line, "top-level expression must be a compile-time call");
        expect(p, ";");
        return n;
    }
    if (tokis(t, "const")) {
        take(p);
        n = mk(p, I_CONST, t->line);
        n->s = id(p);
        expect(p, ":");
        n->a = type_(p);
        expect(p, "=");
        n->b = expr(p, 1);
        expect(p, ";");
        return n;
    }
    if (tokis(t, "struct"))
        return struct_item(p, t);
    if (tokis(t, "law"))
        return law_item(p, t);
    if (tokis(t, "extern"))
        return extern_block(p);
    return fn_item(p);
}

Node *parse_program(const char *src, size_t len, const char *file, Arena *ar, Diag *d)
{
    Parser p;
    Node *prog = NULL;

    memset(&p, 0, sizeof p);
    p.ar = ar;
    p.d = d;
    p.file = arena_strndup(ar, file, strlen(file));
    if (lex(src, len, &p.t, d) != 0)
        return NULL;
    if (setjmp(p.jb) == 0) {
        prog = mk(&p, I_PROGRAM, 1);
        while (peek(&p)->kind != TK_EOF)
            push_item(&p, &prog->list, item(&p));
    } else {
        prog = NULL;
    }
    toks_free(&p.t);
    return prog;
}
