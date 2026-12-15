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
    const Node *paren; /* the last parenthesised expression: `&(a[i..j])` is not a range borrow */
    int dynamic;       /* the file starts with `pragma(dynamic);`: `list[` and `map{` are literals */
    int guard;         /* parsing a match guard: `(x) =>` there ends the guard, it is not a closure */
} Parser;

static Node *expr(Parser *p);
static Node *bin(Parser *p, int minp);
static Node *type_(Parser *p);
static Node *block(Parser *p);
static Node *stmt(Parser *p);
static Node *item(Parser *p);
static Node *or_level(Parser *p);
static Node *postfix(Parser *p);
static Node *if_stmt(Parser *p, int line);
static Node *match_stmt(Parser *p, int line);
static Node *when_stmt(Parser *p, int line);
static Node *gated_stmt(Parser *p, const Tok *t);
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

/* Index of the token that closes the bracket at token k, or -1 (unbalanced or mismatched). */
static long close_of(const Parser *p, size_t k)
{
    char stk[256];
    int sp = 0;

    for (size_t i = k; i < p->t.n; i++) {
        const Tok *t = &p->t.v[i];
        char c;

        if (t->kind != TK_OP || t->len != 1)
            continue;
        c = t->p[0];
        if (c == '(' || c == '[' || c == '{') {
            if (sp == (int)sizeof stk)
                return -1;
            stk[sp++] = c == '(' ? ')' : c == '[' ? ']' : '}';
        } else if (c == ')' || c == ']' || c == '}') {
            if (sp == 0 || stk[--sp] != c)
                return -1;
            if (sp == 0)
                return (long)i;
        }
    }
    return -1;
}

/* The token tree at the `{` under the cursor must be balanced (grammar.md 2.10, E104): the body of a
   quote and the branches of a when. Does not consume anything. */
static void need_balanced(Parser *p, const char *what)
{
    const Tok *open = peek(p);

    if (tokis(open, "{") && close_of(p, p->i) < 0)
        failc(p, 104, open->line, "unbalanced token tree in %s: '{' has no matching '}'", what);
}

/* ---- types -------------------------------------------------------------- */

static const char *const CTORS[] = {
    "own", "ptr", "gc", "ref", "mut", "slice", "slice_mut", "array", NULL
};

static int ctor_name(const char *s, size_t n)
{
    for (int i = 0; CTORS[i]; i++)
        if (strlen(CTORS[i]) == n && memcmp(CTORS[i], s, n) == 0)
            return 1;
    return 0;
}

static int is_ctor(const Tok *t)
{
    return ctor_name(t->p, t->len);
}

/* ref, mut, slice and slice_mut take an optional leading lifetime argument. */
static int takes_life(const char *s)
{
    return strcmp(s, "ref") == 0 || strcmp(s, "mut") == 0 || strcmp(s, "slice") == 0 ||
           strcmp(s, "slice_mut") == 0;
}

/* The first argument of ref(a, T): a name, `_` or `static`. */
static int life_arg(const Node *n)
{
    return n->kind == T_LIFE || n->kind == T_HOLE || n->kind == T_NAME;
}

static int type_node(const Node *n)
{
    switch (n->kind) {
    case T_NAME: case T_CTOR: case T_SLICE: case T_ARRAY: case T_QUAL: case T_APP:
    case T_TUPLE: case T_FN: case T_RESULT: case T_HOLE: case T_CONST: case X_UNSUPPORTED:
        return 1;
    default:
        return 0;
    }
}

static int starts_type(const Tok *t)
{
    if (t->kind == TK_ID)
        return !is_reserved(t) || tokis(t, "const");
    return tokis(t, "&") || tokis(t, "^") || tokis(t, "&&") || tokis(t, "[") || tokis(t, "(") ||
           tokis(t, "$");
}

static Node *type_r(Parser *p, int ao);
static Node *prefix_type(Parser *p, int allow_fn);

/* path = ident { "." ident }: a T_NAME, or a T_QUAL (s: "m.T") when qualified. */
static Node *path_node(Parser *p)
{
    Tok *t = take(p);
    Node *n = mk(p, T_NAME, t->line);
    const char *s = text(p, t);

    while (tokis(peek(p), ".") && peek1(p)->kind == TK_ID && !is_reserved(peek1(p))) {
        size_t a = strlen(s);
        const char *q;
        char *j;

        take(p);
        q = text(p, take(p));
        j = arena_alloc(p->ar, a + strlen(q) + 2);
        memcpy(j, s, a);
        j[a] = '.';
        strcpy(j + a + 1, q);
        s = j;
        n->kind = T_QUAL;
    }
    n->s = s;
    return n;
}

/* A token that can follow the first operand of a const_expr type argument but never a type. */
static int binop_tok(const Tok *t)
{
    static const char *const ops[] = {
        "*", "/", "%", "-", "<<", ">>", "<", ">", "<=", ">=", "==", "!=", "&&", "||", "|", "&",
        "^", "as", NULL
    };

    for (int i = 0; ops[i]; i++)
        if (tokis(t, ops[i]))
            return 1;
    return 0;
}

/* type_arg = type | lifetime | const_expr | dyn_bound (grammar.md 2.5). The parser reads each
   argument as a neutral term; which of the four it is depends on the constructor (Q109). */
static Node *type_arg(Parser *p)
{
    Tok *t = peek(p);
    size_t save = p->i;
    Node *n;

    if (tokis(t, "static")) {
        take(p);
        n = mk(p, T_LIFE, t->line);
        n->s = "static";
        return n;
    }
    if (t->kind == TK_NUM || t->kind == TK_FLOAT || t->kind == TK_CHAR || t->kind == TK_STR ||
        t->kind == TK_DUR || tokis(t, "true") || tokis(t, "false") || tokis(t, "-") ||
        tokis(t, "!") || tokis(t, "~"))
        return expr(p);
    n = type_(p);
    if (binop_tok(peek(p))) {
        p->i = save;
        return expr(p);
    }
    if ((n->kind == T_NAME || n->kind == T_QUAL) && tokis(peek(p), "+")) {
        Node *d = mk(p, T_DYN, n->line);

        list_push(p->ar, &d->list, n);
        while (accept(p, "+")) {
            Tok *b = peek(p);

            if (tokis(b, "static")) {
                take(p);
                n = mk(p, T_LIFE, b->line);
                n->s = "static";
            } else {
                if (b->kind != TK_ID || is_reserved(b))
                    unexpected(p, b, "a bound name");
                n = path_node(p);
            }
            list_push(p->ar, &d->list, n);
        }
        return d;
    }
    return n;
}

/* Name(args) at the "(": a builtin constructor with the arguments the checker models becomes
   T_CTOR (a: type, b: T_LIFE or NULL); every other application is T_APP (generic type, dyn_ref,
   str(a), array(T, N), ...). */
static Node *type_app(Parser *p, Node *name)
{
    Node *n = mk(p, T_APP, name->line);
    int builtin = name->kind == T_NAME && ctor_name(name->s, strlen(name->s));

    n->s = name->s;
    expect(p, "(");
    if (tokis(peek(p), ")"))
        unexpected(p, peek(p), "a type argument");
    for (;;) {
        list_push(p->ar, &n->list, type_arg(p));
        if (!accept(p, ",") || tokis(peek(p), ")"))
            break;
    }
    expect(p, ")");
    if (builtin && n->list.n == 1 && type_node(n->list.v[0])) {
        n->a = n->list.v[0];
    } else if (builtin && n->list.n == 2 && takes_life(n->s) && life_arg(n->list.v[0]) &&
               type_node(n->list.v[1])) {
        Node *l = n->list.v[0];

        n->a = n->list.v[1];
        n->b = mk(p, T_LIFE, l->line);
        n->b->s = l->kind == T_HOLE ? "_" : l->s;
    } else {
        return n;
    }
    n->kind = T_CTOR;
    n->list.n = 0;
    return n;
}

/* After "(": fn_type, tuple or grouping (grammar.md 3 note 4). */
static Node *paren_type(Parser *p, int allow_fn)
{
    Tok *open = take(p);
    NodeList l = {0};
    int trailing = 0;
    Node *n;

    if (!tokis(peek(p), ")")) {
        for (;;) {
            list_push(p->ar, &l, type_(p));
            trailing = 0;
            if (!accept(p, ","))
                break;
            trailing = 1;
            if (tokis(peek(p), ")"))
                break;
        }
    }
    expect(p, ")");
    if (tokis(peek(p), "->")) {
        if (!allow_fn)
            fail(p, peek(p)->line, "a function type after a prefix needs parentheses: write ptr((A) -> R)");
        take(p);
        n = mk(p, T_FN, open->line);
        n->list = l;
        n->a = type_(p);
        return n;
    }
    if (l.n == 0)
        failc(p, 111, open->line, "'()' is not a type: there is no empty tuple (void is the unit type)");
    if (l.n == 1) {
        if (trailing)
            failc(p, 111, open->line, "a one-element tuple '(T,)' does not exist: write T");
        return l.v[0];
    }
    n = mk(p, T_TUPLE, open->line);
    n->list = l;
    return n;
}

static Node *type_term(Parser *p, int allow_fn)
{
    Tok *t = peek(p);
    Node *n;

    if (tokis(t, "("))
        return paren_type(p, allow_fn);
    if (tokis(t, "[")) {
        take(p);
        if (accept(p, "]")) {
            n = mk(p, T_SLICE, t->line);
            n->a = type_(p);
            return n;
        }
        n = mk(p, T_ARRAY, t->line);
        n->a = expr(p);
        expect(p, "]");
        n->b = type_(p);
        return n;
    }
    if (tokis(t, "$")) {
        take(p);
        if (!p->quote)
            failc(p, 103, t->line, "'$' outside a quote { ... } (splices exist only inside a quote)");
        n = unsupported(p, "type splice", t->line);
        n->a = mk(p, E_SPLICE, t->line);
        n->a->a = mk(p, E_ID, peek(p)->line);
        n->a->a->s = id(p);
        return n;
    }
    if (tokis(t, "*"))
        fail(p, t->line, "'*' type is not SafeC; use ptr(T)");
    if (t->kind == TK_ID) {
        if (tokis(t, "_")) {
            take(p);
            return mk(p, T_HOLE, t->line);
        }
        if (is_reserved(t))
            reserved_fail(p, t);
        n = path_node(p);
        if (tokis(peek(p), "("))
            return type_app(p, n);
        return n;
    }
    if (t->kind == TK_EOF)
        fail(p, t->line, "bad type near end of file");
    fail(p, t->line, "bad type near '%.*s'", (int)t->len, t->p);
}

static Node *ctor_wrap(Parser *p, const Tok *t, const char *name, Node *inner)
{
    Node *n = mk(p, T_CTOR, t->line);

    n->s = name;
    n->a = inner;
    return n;
}

/* prefix_type = prefix_op prefix_type | type_term. `&T` is ref(_, T) and `^T` is mut(_, T) with the
   lifetime elided (kept as NULL, like ref(T)); `^[]T` is slice_mut(_, T) (language.md 4.3). */
static Node *prefix_type(Parser *p, int allow_fn)
{
    Tok *t = peek(p);

    if (tokis(t, "&&")) {
        take(p);
        return ctor_wrap(p, t, "ref", ctor_wrap(p, t, "ref", prefix_type(p, 0)));
    }
    if (tokis(t, "&")) {
        take(p);
        return ctor_wrap(p, t, "ref", prefix_type(p, 0));
    }
    if (tokis(t, "^")) {
        take(p);
        if (tokis(peek(p), "[") && tokis(peek1(p), "]")) {
            take(p);
            take(p);
            return ctor_wrap(p, t, "slice_mut", type_(p));
        }
        return ctor_wrap(p, t, "mut", prefix_type(p, 0));
    }
    if (tokis(t, "const") && starts_type(peek1(p))) {
        Node *n;

        take(p);
        n = mk(p, T_CONST, t->line);
        n->a = prefix_type(p, 0);
        return n;
    }
    if (t->kind == TK_ID && (tokis(t, "own") || tokis(t, "ptr") || tokis(t, "gc") ||
                             tokis(t, "ref") || tokis(t, "mut")) &&
        !tokis(peek1(p), "(") && starts_type(peek1(p))) {
        const Tok *n1 = peek1(p);

        if ((tokis(t, "ref") || tokis(t, "mut")) && n1->kind == TK_ID && !is_reserved(n1) &&
            peek(p)[2].kind == TK_ID && !is_reserved(&peek(p)[2]))
            fail(p, t->line, "'%.*s a T' is not SafeC; write %.*s(a, T)", (int)t->len, t->p,
                 (int)t->len, t->p);
        take(p);
        return ctor_wrap(p, t, text(p, t), prefix_type(p, 0));
    }
    return type_term(p, allow_fn);
}

/* type = fn_type | result_type; `ao` is 0 for the target of `as`, where `or` is the level-11
   fallback operator and not the type `T or E`. */
static Node *type_r(Parser *p, int ao)
{
    Node *n = prefix_type(p, 1);

    if (n->kind != T_FN && ao && tokis(peek(p), "or")) {
        Node *r = mk(p, T_RESULT, peek(p)->line);

        take(p);
        r->a = n;
        r->b = prefix_type(p, 0);
        if (tokis(peek(p), "or"))
            failc(p, 106, peek(p)->line, "'or' does not chain: parenthesise (T or E) or E");
        return r;
    }
    return n;
}

static Node *type_(Parser *p)
{
    return type_r(p, 1);
}

static Node *cast_type(Parser *p)
{
    return type_r(p, 0);
}

/* ---- expressions -------------------------------------------------------- */

/* A token that can begin the element type of `[N]T{`. */
static int arr_type_start(const Tok *t)
{
    if (t->kind == TK_ID)
        return !is_reserved(t) || is_ctor(t) || tokis(t, "const");
    return tokis(t, "&") || tokis(t, "^") || tokis(t, "[");
}

/* Called after `[`: a list [e, ...] or an array literal [N]T{e, ...}. */
static Node *list_lit(Parser *p, const Tok *open)
{
    Node *n = mk(p, E_ARRLIT, open->line);
    Node *first = expr(p);

    if (accept(p, "]")) {
        if (arr_type_start(peek(p))) {
            Node *at = mk(p, T_ARRAY, open->line);

            at->a = first;
            at->b = type_(p);
            expect(p, "{");
            n->b = at;
            while (!accept(p, "}")) {
                list_push(p->ar, &n->list, expr(p));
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
        list_push(p->ar, &n->list, expr(p));
    expect(p, "]");
    return n;
}

/* Called after `quote`: a quote body is statements, items, or one tail expression. */
static Node *quote_lit(Parser *p, const Tok *q)
{
    Node *e = mk(p, E_QUOTE, q->line);
    Node *b = mk(p, S_BLOCK, q->line);

    need_balanced(p, "quote");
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

/* At `(` already taken: `(name) => {` starts a block literal (compile-time code, E_LAMBDA). */
static int lambda_ahead(Parser *p)
{
    size_t i = p->i;

    return !p->guard && i + 3 < p->t.n && p->t.v[i].kind == TK_ID && tokis(&p->t.v[i + 1], ")") &&
           tokis(&p->t.v[i + 2], "=>") && tokis(&p->t.v[i + 3], "{");
}

/* True when the group at token k (a `(`) is a function type `(A) -> R` and not a closure
   `(a) -> R => body`: the closure has a `=>` right after its result type (Q107, Q109). */
static int fn_type_at(const Parser *p, size_t k)
{
    long c = close_of(p, k);
    int d = 0;

    if (c < 0 || (size_t)c + 1 >= p->t.n || !tokis(&p->t.v[c + 1], "->"))
        return 0;
    for (size_t i = (size_t)c + 2; i < p->t.n; i++) {
        const Tok *t = &p->t.v[i];

        if (t->kind == TK_EOF)
            return 1;
        if (t->kind != TK_OP)
            continue;
        if (tokis(t, "(") || tokis(t, "[") || tokis(t, "{"))
            d++;
        else if (d > 0 && (tokis(t, ")") || tokis(t, "]") || tokis(t, "}")))
            d--;
        else if (d == 0 && tokis(t, "=>"))
            return 0;
        else if (d == 0 && (tokis(t, ",") || tokis(t, ")") || tokis(t, "]") || tokis(t, "}") || tokis(t, ";")))
            return 1;
    }
    return 1;
}

/* At `(` already taken: the group is a closure parameter list when `use`, `->` or `=>` follows its
   `)` (Q107); inside a match guard a bare `=>` ends the guard instead. */
static int closure_ahead(Parser *p)
{
    long c = close_of(p, p->i - 1);
    const Tok *n;

    if (c < 0 || (size_t)c + 1 >= p->t.n)
        return 0;
    n = &p->t.v[c + 1];
    return tokis(n, "use") || tokis(n, "->") || (tokis(n, "=>") && !p->guard);
}

/* closure = "(" [params] ")" [ "use" "[" captures "]" ] [ "->" type ] "=>" ( block | expr ); the `(`
   is taken. */
static Node *closure_lit(Parser *p, const Tok *open)
{
    Node *n = mk(p, X_CLOSURE, open->line);

    while (!accept(p, ")")) {
        Node *pa = mk(p, I_PARAM, peek(p)->line);

        if (accept(p, "var"))
            pa->flag = 2;
        pa->s = id(p);
        if (accept(p, ":"))
            pa->a = type_(p);
        list_push(p->ar, &n->list, pa);
        if (!accept(p, ",")) {
            expect(p, ")");
            break;
        }
    }
    if (tokis(peek(p), "use")) {
        Node *cap = unsupported(p, "closure captures", peek(p)->line);

        take(p);
        expect(p, "[");
        while (!accept(p, "]")) {
            const Tok *t = peek(p);
            Node *c;

            if (tokis(t, "&") || tokis(t, "^")) {
                take(p);
                c = mk(p, E_UN, t->line);
                c->s = text(p, t);
                c->a = mk(p, E_ID, peek(p)->line);
                c->a->s = id(p);
            } else {
                c = mk(p, E_ID, t->line);
                c->s = id(p);
            }
            list_push(p->ar, &cap->list, c);
            if (!accept(p, ",")) {
                expect(p, "]");
                break;
            }
        }
        n->c = cap;
    }
    if (accept(p, "->"))
        n->a = type_(p);
    expect(p, "=>");
    n->b = tokis(peek(p), "{") ? block(p) : expr(p);
    return n;
}

/* After `(`: a grouping `(e)` or a tuple `(a, b, ...)` (Q108); `()` and `(a,)` are E111. */
static Node *group_or_tuple(Parser *p, const Tok *open)
{
    Node *e, *tu;

    if (tokis(peek(p), ")"))
        failc(p, 111, open->line, "'()' is not an expression: there is no empty tuple (language.md 4.3d)");
    e = expr(p);
    if (!accept(p, ",")) {
        expect(p, ")");
        p->paren = e;
        return e;
    }
    if (tokis(peek(p), ")"))
        failc(p, 111, open->line, "a one-element tuple does not exist: write the element without a comma");
    tu = mk(p, X_TUPLE, open->line);
    list_push(p->ar, &tu->list, e);
    for (;;) {
        list_push(p->ar, &tu->list, expr(p));
        if (!accept(p, ","))
            break;
        if (tokis(peek(p), ")"))
            break;
    }
    expect(p, ")");
    return tu;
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

enum { P_CMP = 3, P_BIT = 4 };

static int binprec(const Tok *t)
{
    static const struct {
        const char *op;
        int prec;
    } tbl[] = {
        /* grammar.md 2.8 / language.md 7.1, loosest first (`or` and `as` have their own functions):
           || && comparisons bitwise(& ^ |) shifts + - * / % */
        {"||", 1}, {"&&", 2}, {"==", P_CMP}, {"!=", P_CMP}, {"<", P_CMP}, {"<=", P_CMP},
        {">", P_CMP}, {">=", P_CMP}, {"&", P_BIT}, {"^", P_BIT}, {"|", P_BIT}, {"<<", 5}, {">>", 5},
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

/* In a condition head, `Name { field: <literal>` can only be a struct literal written without
   parentheses (a block starting with a label is followed by a statement, not a literal): E105. */
static int cond_lit_ahead(Parser *p)
{
    const Tok *v;

    if (!tokis(peek(p), "{") || p->i + 3 >= p->t.n || p->t.v[p->i + 1].kind != TK_ID ||
        !tokis(&p->t.v[p->i + 2], ":"))
        return 0;
    v = &p->t.v[p->i + 3];
    return v->kind == TK_NUM || v->kind == TK_FLOAT || v->kind == TK_STR || v->kind == TK_CHAR ||
           tokis(v, "true") || tokis(v, "false") || tokis(v, "null");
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
        fi->a = expr(p);
        list_push(p->ar, &n->list, fi);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
    return n;
}

/* dyn_literal (dyn.md 3): `list[ e, ... ]` after the `list` token, `map{ k: v, ... }` after `map`;
   only in a dynamic file. */
static Node *dyn_list(Parser *p, const Tok *t)
{
    Node *n = mk(p, X_DYNLIST, t->line);

    expect(p, "[");
    while (!accept(p, "]")) {
        list_push(p->ar, &n->list, expr(p));
        if (!accept(p, ",")) {
            expect(p, "]");
            break;
        }
    }
    return n;
}

static Node *dyn_map(Parser *p, const Tok *t)
{
    Node *n = mk(p, X_DYNMAP, t->line);

    expect(p, "{");
    while (!accept(p, "}")) {
        Node *en = mk(p, E_FINIT, peek(p)->line);

        en->a = expr(p);
        expect(p, ":");
        en->b = expr(p);
        list_push(p->ar, &n->list, en);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
    return n;
}

static Node *pat_(Parser *p);

/* select_arm = [ pattern "=" ] select_op "=>" block; select_op = postfix | timeout(e) | cancelled | default. */
static Node *select_arm(Parser *p)
{
    Node *a = mk(p, X_SELARM, peek(p)->line);
    const Tok *t = peek(p);
    int eq = 0;

    if (tokis(t, "timeout") && tokis(peek1(p), "(")) {
        take(p);
        take(p);
        a->s = "timeout";
        a->b = expr(p);
        expect(p, ")");
    } else if (tokis(t, "cancelled") && tokis(peek1(p), "=>")) {
        take(p);
        a->s = "cancelled";
    } else if (tokis(t, "default") && tokis(peek1(p), "=>")) {
        take(p);
        a->s = "default";
    } else {
        int d = 0;

        for (size_t i = p->i; i < p->t.n && p->t.v[i].kind != TK_EOF; i++) {
            const Tok *u = &p->t.v[i];

            if (tokis(u, "(") || tokis(u, "[") || tokis(u, "{"))
                d++;
            else if (tokis(u, ")") || tokis(u, "]") || tokis(u, "}"))
                d--;
            if (d < 0 || (d == 0 && (tokis(u, "=>") || tokis(u, ";"))))
                break;
            if (d == 0 && tokis(u, "=")) {
                eq = 1;
                break;
            }
        }
        if (eq) {
            a->a = pat_(p);
            expect(p, "=");
        }
        a->b = postfix(p);
    }
    expect(p, "=>");
    a->c = block(p);
    return a;
}

/* select_expr = "select" "{" { select_arm } "}"; the `select` is taken and a `{` follows. */
static Node *select_expr(Parser *p, const Tok *t)
{
    Node *n = mk(p, X_SELECT, t->line);

    expect(p, "{");
    while (!accept(p, "}")) {
        if (peek(p)->kind == TK_EOF)
            unexpected(p, peek(p), "'}'");
        list_push(p->ar, &n->list, select_arm(p));
    }
    return n;
}

/* The reserved and contextual words that begin a primary (grammar.md 2.8, 2.10); NULL when `t`
   (already taken) is none of them. The block-bodied forms are statements the back end models, so in
   expression position they are gated around the statement node. */
static Node *special(Parser *p, const Tok *t)
{
    Node *e;
    const char *what = NULL;

    if (tokis(t, "start") || tokis(t, "spawn")) {
        e = mk(p, tokis(t, "start") ? X_START : X_SPAWN, t->line);
        e->a = or_level(p);
        return e;
    }
    if (tokis(t, "if"))
        what = "if expression";
    else if (tokis(t, "match"))
        what = "match expression";
    else if (tokis(t, "{"))
        what = "block expression";
    else if (tokis(t, "unsafe") && tokis(peek(p), "{"))
        what = "unsafe block expression";
    else if (tokis(t, "when") && tokis(peek(p), "("))
        what = "when expression";
    else if (tokis(t, "scope") && (tokis(peek(p), "{") || tokis(peek(p), "timeout"))) {
        p->i--;
        return gated_stmt(p, t);
    }
    if (what) {
        int ns = p->nostruct;

        e = unsupported(p, what, t->line);
        p->nostruct = 0;
        if (tokis(t, "if"))
            e->a = if_stmt(p, t->line);
        else if (tokis(t, "match"))
            e->a = match_stmt(p, t->line);
        else if (tokis(t, "{")) {
            p->i--;
            e->a = block(p);
        } else if (tokis(t, "unsafe")) {
            e->a = block(p);
        } else {
            p->i--;
            e->a = when_stmt(p, t->line);
        }
        p->nostruct = ns;
        return e;
    }
    if (tokis(t, "select") && tokis(peek(p), "{") && !p->nostruct)
        return select_expr(p, t);
    if (p->dynamic && tokis(t, "list") && tokis(peek(p), "["))
        return dyn_list(p, t);
    if (p->dynamic && tokis(t, "map") && tokis(peek(p), "{") && !p->nostruct)
        return dyn_map(p, t);
    return NULL;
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
    if (tokis(t, "(")) {
        if (lambda_ahead(p))
            return lambda_lit(p, t);
        if (closure_ahead(p))
            return closure_lit(p, t);
        return group_or_tuple(p, t);
    }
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
    if ((e = special(p, t)) != NULL)
        return e;
    if (is_reserved(t))
        reserved_fail(p, t);
    if (t->kind == TK_ID && !p->nostruct && struct_lit_ahead(p))
        return struct_lit(p, t);
    if (t->kind == TK_ID && p->nostruct && cond_lit_ahead(p))
        failc(p, 105, peek(p)->line, "struct literal in a condition needs parentheses: (%.*s { ... })",
              (int)t->len, t->p);
    if (t->kind == TK_ID) {
        e = mk(p, E_ID, t->line);
        e->s = text(p, t);
        return e;
    }
    if (t->kind == TK_EOF)
        fail(p, t->line, "unexpected end of file in expression");
    fail(p, t->line, "unexpected '%.*s' in expression", (int)t->len, t->p);
}

/* At the start of a call argument: is the term only a type (Q109)? A prefix `&`/`^` chain then `[]T`,
   `[N]T` not followed by `{`, `_`, a function type `(A) -> R`, `const T` or a prefix word `own ptr T`. */
static int type_only_ahead(Parser *p)
{
    size_t k = p->i;
    const Tok *t;

    while (tokis(&p->t.v[k], "&") || tokis(&p->t.v[k], "^") || tokis(&p->t.v[k], "&&"))
        k++;
    t = &p->t.v[k];
    if (tokis(t, "[")) {
        long c = close_of(p, k);

        if (c < 0)
            return 0;
        if ((size_t)c == k + 1)
            return 1;
        if (!arr_type_start(&p->t.v[c + 1]))
            return 0;
        for (size_t i = k + 1, d = 0; i < (size_t)c; i++) {
            const Tok *u = &p->t.v[i];

            if (tokis(u, "(") || tokis(u, "[") || tokis(u, "{"))
                d++;
            else if (tokis(u, ")") || tokis(u, "]") || tokis(u, "}"))
                d--;
            else if (d == 0 && tokis(u, ","))
                return 0;
        }
        for (size_t i = (size_t)c + 1; i < p->t.n; i++) {
            const Tok *u = &p->t.v[i];

            if (u->kind == TK_EOF || tokis(u, ",") || tokis(u, ")") || tokis(u, "]") || tokis(u, "}") ||
                tokis(u, ";"))
                return 1;
            if (tokis(u, "{"))
                return 0;
            if (tokis(u, "(") || tokis(u, "[")) {
                long e = close_of(p, i);

                if (e < 0)
                    return 1;
                i = (size_t)e;
            }
        }
        return 1;
    }
    if (tokis(t, "_"))
        return tokis(&p->t.v[k + 1], ",") || tokis(&p->t.v[k + 1], ")");
    if (tokis(t, "("))
        return fn_type_at(p, k);
    if (tokis(t, "const"))
        return 1;
    if (t->kind == TK_ID && is_ctor(t)) {
        const Tok *n = &p->t.v[k + 1];

        return n->kind == TK_ID || tokis(n, "[") || tokis(n, "&") || tokis(n, "^");
    }
    return 0;
}

/* arg_term = expr | type, one neutral term (Q109): a form that is only a type becomes X_TYPEARG; a name
   or `name(args)` is parsed as an expression and elaborated later. */
static Node *arg_term(Parser *p)
{
    Node *w;

    if (!type_only_ahead(p))
        return expr(p);
    w = mk(p, X_TYPEARG, peek(p)->line);
    w->a = type_(p);
    return w;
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
        list_push(p->ar, &n->list, arg_term(p));
        while (accept(p, ",")) {
            if (tokis(peek(p), ")"))
                break;
            list_push(p->ar, &n->list, arg_term(p));
        }
        expect(p, ")");
    }
    if (callee->kind == E_DOT) {
        n->kind = X_MCALL;
        n->s = callee->s;
        n->a = callee->a;
        n->line = callee->line;
    }
    return n;
}

/* Called at `[`: index or range index `[lo..hi]`, `[lo..=hi]`, `[..hi]`, `[lo..]`, `[..]`;
   range bounds are lor_level (no `or`). */
static Node *subscript(Parser *p, Node *base)
{
    const Tok *open = take(p);
    const Tok *op;
    Node *n;
    Node *idx = NULL;

    if (!tokis(peek(p), "..") && !tokis(peek(p), "..="))
        idx = expr(p);
    op = peek(p);
    if (!tokis(op, "..") && !tokis(op, "..=")) {
        expect(p, "]");
        n = mk(p, E_INDEX, open->line);
        n->a = base;
        n->b = idx;
        return n;
    }
    if (idx && (idx->kind == X_OR || idx->kind == X_OR_ELSE))
        fail(p, op->line, "'or' cannot be a range bound without parentheses");
    take(p);
    n = mk(p, E_SLICE, open->line);
    n->a = base;
    n->b = idx;
    n->s = text(p, op);
    if (!tokis(peek(p), "]")) {
        int ns = p->nostruct;

        p->nostruct = 0;
        n->c = bin(p, 1);
        p->nostruct = ns;
    } else if (tokis(op, "..=")) {
        fail(p, op->line, "'..=' needs an upper bound");
    }
    expect(p, "]");
    return n;
}

/* A struct literal after a type application `Map(K, V) { ... }` or a qualified name `m.T { ... }`
   (the plain `Name { ... }` is E_SLIT, made by primary): `e` must be such a path. */
static int type_path(const Node *e)
{
    if (e->kind != E_CALL && e->kind != E_DOT)
        return 0;
    if (e->kind == E_CALL)
        e = e->a;
    while (e->kind == E_DOT)
        e = e->a;
    return e->kind == E_ID;
}

static Node *gen_struct_lit(Parser *p, Node *head)
{
    Node *n = mk(p, X_GSLIT, head->line);
    Node *sl = struct_lit(p, peek(p));

    n->a = head;
    n->s = head->kind == E_CALL ? "generic struct literal" : "qualified struct literal";
    n->list = sl->list;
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
            if (peek(p)->kind == TK_NUM) {
                d = unsupported(p, "tuple field", t->line);
                d->a = e;
                d->b = mk(p, E_NUM, peek(p)->line);
                d->b->s = text(p, take(p));
            } else {
                d = mk(p, E_DOT, t->line);
                d->a = e;
                d->s = id(p);
            }
            e = d;
        } else if (tokis(t, "[")) {
            e = subscript(p, e);
        } else if (tokis(t, "(")) {
            e = call(p, e);
        } else if (tokis(t, "?")) {
            Node *q = mk(p, X_TRY, t->line);

            take(p);
            q->a = e;
            e = q;
        } else if (tokis(t, "{") && type_path(e)) {
            if (p->nostruct) {
                if (cond_lit_ahead(p))
                    failc(p, 105, t->line, "struct literal in a condition needs parentheses: "
                          "(T { ... })");
                return e;
            }
            if (!struct_lit_ahead(p))
                return e;
            e = gen_struct_lit(p, e);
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
    Node *e, *sl;

    if (tokis(t, "-") || tokis(t, "!") || tokis(t, "~") || tokis(t, "*") || tokis(t, "&") || tokis(t, "^")) {
        take(p);
        e = mk(p, E_UN, t->line);
        e->s = text(p, t);
        e->a = unary(p);
        if ((t->p[0] == '&' || t->p[0] == '^') && e->a->kind == E_SLICE && e->a != p->paren) {
            /* range borrow (Q106, Q134): `&a[i..j]` is the shared slice `a[i..j]` */
            if (t->p[0] == '&')
                return e->a;
            sl = unsupported(p, "exclusive slice ^a[lo..hi]", t->line);
            sl->a = e->a;
            return sl;
        }
        return e;
    }
    return postfix(p);
}

/* Level 3 (Q134): `as` binds looser than the prefix operators and tighter than `*`. */
static Node *cast_level(Parser *p)
{
    Node *e = unary(p);

    while (tokis(peek(p), "as")) {
        Tok *at = take(p);
        Node *c = mk(p, E_CAST, at->line);

        c->a = e;
        c->b = cast_type(p);
        e = c;
    }
    return e;
}

/* Levels 4..10 by precedence climbing over binprec(). Comparisons do not chain (E106); a level-7
   chain uses one of & ^ | (E108). */
static Node *bin(Parser *p, int minp)
{
    Node *lhs = cast_level(p);
    const Tok *bitop = NULL;

    for (;;) {
        Tok *t = peek(p);
        int prec = binprec(t);
        Node *n;

        if (!prec || prec < minp)
            return lhs;
        if (prec == P_BIT && bitop && !(t->len == bitop->len && t->p[0] == bitop->p[0]))
            failc(p, 108, t->line, "'%.*s' and '%.*s' cannot be mixed without parentheses "
                  "(write a %.*s (b %.*s c) to keep the C grouping)",
                  (int)bitop->len, bitop->p, (int)t->len, t->p, (int)bitop->len, bitop->p,
                  (int)t->len, t->p);
        bitop = prec == P_BIT ? t : NULL;
        take(p);
        n = mk(p, E_BIN, t->line);
        n->s = text(p, t);
        n->a = lhs;
        n->b = bin(p, prec + 1);
        lhs = n;
        if (prec == P_CMP && binprec(peek(p)) == P_CMP)
            failc(p, 106, peek(p)->line, "comparisons do not chain: write a < b && b < c");
    }
}

/* Level 11: `e or fallback` and `e or else [(p)] { ... }`, non-associative (E106). Both parse into
   their own kinds, which the E499 gate rejects: the back end has no Result or Option. */
static Node *or_level(Parser *p)
{
    Node *lhs = bin(p, 1);
    const Tok *t = peek(p);
    Node *n;

    if (!tokis(t, "or"))
        return lhs;
    take(p);
    if (accept(p, "else")) {
        n = mk(p, X_OR_ELSE, t->line);
        if (accept(p, "(")) {
            n->s = id(p);
            expect(p, ")");
        }
        n->a = lhs;
        n->b = block(p);
    } else {
        n = mk(p, X_OR, t->line);
        n->a = lhs;
        n->b = bin(p, 1);
    }
    if (tokis(peek(p), "or"))
        failc(p, 106, peek(p)->line, "'or' does not chain: parenthesise, (a or b) or c");
    return n;
}

static int is_assign_op(const Tok *t)
{
    static const char *const ops[] = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", NULL};

    for (int i = 0; ops[i]; i++)
        if (tokis(t, ops[i]))
            return 1;
    return 0;
}

/* Assignment is a statement (grammar.md 2.6): an assignment operator after an expression anywhere
   else (`x = y = 1`, `if (x = 1)`) is E107. */
static void no_assign(Parser *p)
{
    const Tok *t = peek(p);

    if (is_assign_op(t))
        failc(p, 107, t->line, "'%.*s' is an assignment, which is a statement, not an expression "
              "(use '==' to compare)", (int)t->len, t->p);
}

/* An expression in a context that allows struct literals (parentheses, brackets, arguments, bodies),
   or the place at the start of an assignment statement (the caller handles the operator). */
static Node *lhs_expr(Parser *p)
{
    int ns = p->nostruct, ng = p->guard;
    Node *e;

    p->nostruct = 0;
    p->guard = 0;
    e = or_level(p);
    p->nostruct = ns;
    p->guard = ng;
    return e;
}

/* The guard of a match arm: an expression where a `(x)` before `=>` is not a closure. */
static Node *guard_expr(Parser *p)
{
    int ns = p->nostruct;
    Node *e;

    p->nostruct = 0;
    p->guard = 1;
    e = or_level(p);
    p->guard = 0;
    p->nostruct = ns;
    no_assign(p);
    return e;
}

static Node *expr(Parser *p)
{
    Node *e = lhs_expr(p);

    no_assign(p);
    return e;
}

/* ---- statements --------------------------------------------------------- */

/* A block: statements and an optional tail expression (grammar.md 2.6, language.md 8.2). The tail of
   a function body is its return value (S_RETURN, flag 1); the tail of a quote body stays S_EXPR
   flag 2; any other tail value is not modelled (X_UNSUPPORTED "block tail value"). */
static Node *block_x(Parser *p, int fnbody)
{
    Node *b = mk(p, S_BLOCK, peek(p)->line);
    Node *l;

    expect(p, "{");
    while (!accept(p, "}")) {
        if (accept(p, ";"))
            continue;
        list_push(p->ar, &b->list, stmt(p));
    }
    if (b->list.n == 0 || p->quote)
        return b;
    l = b->list.v[b->list.n - 1];
    if (l->kind != S_EXPR || l->flag != 2)
        return b;
    if (fnbody) {
        l->kind = S_RETURN;
        l->flag = 1;
    } else {
        Node *u = unsupported(p, "block tail value", l->line);

        u->a = l->a;
        b->list.v[b->list.n - 1] = u;
    }
    return b;
}

static Node *block(Parser *p)
{
    return block_x(p, 0);
}

static Node *fn_body(Parser *p)
{
    return block_x(p, 1);
}

/* ---- patterns (grammar.md 2.7; G8 completes them) ------------------------------------------ */

static Node *patn(Parser *p, const char *form, int line)
{
    Node *n = mk(p, X_PAT, line);

    n->s = form;
    return n;
}

/* [ "-" ] int_literal | char_literal | string_literal | true | false, as an expression node. */
static Node *pat_lit(Parser *p)
{
    const Tok *t = peek(p);
    Node *e;

    if (accept(p, "-")) {
        e = mk(p, E_UN, t->line);
        e->s = "-";
        if (peek(p)->kind != TK_NUM)
            unexpected(p, peek(p), "an integer literal");
        e->a = mk(p, E_NUM, peek(p)->line);
        e->a->s = text(p, take(p));
        return e;
    }
    take(p);
    if (t->kind == TK_NUM) {
        e = mk(p, E_NUM, t->line);
        e->s = text(p, t);
    } else if (t->kind == TK_STR) {
        e = mk(p, E_STR, t->line);
        e->s = text(p, t);
    } else if (t->kind == TK_CHAR) {
        e = unsupported(p, "char literal", t->line);
    } else {
        e = mk(p, E_BOOL, t->line);
        e->s = tokis(t, "true") ? "1" : "0";
    }
    return e;
}

static Node *pat_single(Parser *p);

/* pattern_list = pattern { "," pattern } [ "," ], up to the closing token `close` (taken). */
static void pat_list(Parser *p, Node *host, const char *close)
{
    while (!accept(p, close)) {
        list_push(p->ar, &host->list, pat_(p));
        if (!accept(p, ",")) {
            expect(p, close);
            break;
        }
    }
}

/* field_pattern_list = field_pattern { "," field_pattern } [ "," ] [ ".." ] | ".."; the `{` is taken. */
static void pat_fields(Parser *p, Node *host)
{
    while (!accept(p, "}")) {
        Node *f;

        if (accept(p, "..")) {
            host->flag = 1;
            expect(p, "}");
            break;
        }
        f = patn(p, NULL, peek(p)->line);
        f->s = id(p);
        if (accept(p, ":"))
            f->a = pat_(p);
        list_push(p->ar, &host->list, f);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
}

static Node *pat_single(Parser *p)
{
    const Tok *t = peek(p);
    Node *n;

    if (tokis(t, "_")) {
        take(p);
        return patn(p, "_", t->line);
    }
    if (tokis(t, "(")) {
        take(p);
        n = patn(p, "tuple", t->line);
        list_push(p->ar, &n->list, pat_(p));
        if (!accept(p, ","))
            fail(p, t->line, "a tuple pattern has two or more patterns separated by ','");
        if (tokis(peek(p), ")"))
            failc(p, 111, t->line, "a one-element tuple pattern does not exist");
        pat_list(p, n, ")");
        return n;
    }
    if (tokis(t, "-") || t->kind == TK_NUM || t->kind == TK_CHAR || t->kind == TK_STR ||
        tokis(t, "true") || tokis(t, "false")) {
        Node *lo = pat_lit(p);

        if (!accept(p, "..=")) {
            n = patn(p, "lit", t->line);
            n->a = lo;
            return n;
        }
        n = patn(p, "range", t->line);
        n->a = lo;
        n->b = pat_lit(p);
        return n;
    }
    if (t->kind == TK_ID && !is_reserved(t)) {
        Node *path = mk(p, E_ID, t->line);
        char *s = (char *)text(p, take(p));

        while (tokis(peek(p), ".") && peek1(p)->kind == TK_ID && !is_reserved(peek1(p))) {
            const char *q;
            char *j;

            take(p);
            q = text(p, take(p));
            j = arena_alloc(p->ar, strlen(s) + strlen(q) + 2);
            sprintf(j, "%s.%s", s, q);
            s = j;
        }
        path->s = s;
        if (accept(p, "(")) {
            n = patn(p, "variant", t->line);
            n->a = path;
            pat_list(p, n, ")");
        } else if (tokis(peek(p), "{")) {
            take(p);
            n = patn(p, "struct", t->line);
            n->a = path;
            pat_fields(p, n);
        } else {
            n = patn(p, "name", t->line);
            n->a = path;
        }
        return n;
    }
    if (is_reserved(t))
        reserved_fail(p, t);
    unexpected(p, t, "a pattern");
}

/* or_pattern = single { "|" single } */
static Node *pat_(Parser *p)
{
    Node *n = pat_single(p);
    Node *o;

    if (!tokis(peek(p), "|"))
        return n;
    o = patn(p, "or", n->line);
    list_push(p->ar, &o->list, n);
    while (accept(p, "|"))
        list_push(p->ar, &o->list, pat_single(p));
    return o;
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
    e = or_level(p);
    p->nostruct = ns;
    no_assign(p);
    return e;
}

/* The pattern of a match arm (grammar.md 2.7). An integer literal, optionally negative, alone keeps
   the prototype's form (the text goes to arm->s); every other pattern is an X_PAT in arm->b, gated.
   G8 models patterns in the checker. */
static void pattern(Parser *p, Node *a)
{
    size_t k = p->i + (tokis(peek(p), "-") ? 1 : 0);
    const Tok *num = &p->t.v[k < p->t.n ? k : p->t.n - 1];
    const Tok *nx = &p->t.v[k + 1 < p->t.n ? k + 1 : p->t.n - 1];

    if (num->kind == TK_NUM && (tokis(nx, "=>") || tokis(nx, "if"))) {
        int neg = accept(p, "-");

        a->s = arm_pattern(p, neg, take(p));
        return;
    }
    a->b = pat_(p);
}

/* arm = arm_head "=>" ( block | expr "," ); arm_head = "default" | pattern [ "if" expr ].
   A guard and an expression arm are parsed and gated (arm->c). */
static Node *arm(Parser *p)
{
    Node *a = mk(p, S_ARM, peek(p)->line);
    const Tok *t = peek(p);

    if (accept(p, "default")) {
        a->s = "default";
        if (tokis(peek(p), "if"))
            fail(p, peek(p)->line, "the default arm takes no guard (spec Q121)");
    } else {
        pattern(p, a);
        if (tokis(peek(p), "if")) {
            take(p);
            a->c = unsupported(p, "match guard", t->line);
            a->c->a = guard_expr(p);
        }
    }
    expect(p, "=>");
    if (tokis(peek(p), "{")) {
        a->a = block(p);
        accept(p, ",");
    } else {
        Node *b = mk(p, S_BLOCK, peek(p)->line);
        Node *s = mk(p, S_EXPR, peek(p)->line);

        s->a = expr(p);
        list_push(p->ar, &b->list, s);
        a->a = b;
        if (!a->c)
            a->c = unsupported(p, "expression arm", s->line);
        expect(p, ",");
    }
    return a;
}

static Node *match_stmt(Parser *p, int line)
{
    Node *n = mk(p, S_MATCH, line);

    n->a = head_expr(p);
    expect(p, "{");
    while (!accept(p, "}"))
        list_push(p->ar, &n->list, arm(p));
    return n;
}

/* binder = ident | "_" | "(" binder "," binder { "," binder } [ "," ] ")"; a tuple binder is parsed
   into the list of host (nested binders are X_UNSUPPORTED "tuple binder"). */
static void tuple_binder(Parser *p, Node *host)
{
    const Tok *open = take(p);

    for (;;) {
        const Tok *t = peek(p);
        Node *b;

        if (tokis(t, "(")) {
            b = unsupported(p, "tuple binder", t->line);
            tuple_binder(p, b);
        } else {
            b = mk(p, E_ID, t->line);
            b->s = tokis(t, "_") ? (take(p), "_") : id(p);
        }
        list_push(p->ar, &host->list, b);
        if (!accept(p, ","))
            break;
        if (tokis(peek(p), ")"))
            break;
    }
    expect(p, ")");
    if (host->list.n < 2)
        failc(p, 111, open->line, "a tuple binder has two or more names");
}

/* let_stmt = ("const" | "var") binder [":" type] ["=" expr] ";". `semi` is 0 for a C-style for
   initialiser, which needs the "=" and has no ";". A tuple or "_" binder is gated. Whether a missing
   initialiser is allowed (Zeroable, language.md 6.1) is the checker's. */
static Node *decl_core(Parser *p, const Tok *kw, int semi)
{
    const Tok *bt;
    const char *what = NULL;
    Node *n, *host = NULL;
    const char *name = NULL;

    take(p);
    bt = peek(p);
    if (tokis(bt, "(")) {
        what = "tuple destructuring";
        host = unsupported(p, what, kw->line);
        tuple_binder(p, host);
    } else if (tokis(bt, "_")) {
        take(p);
        what = "wildcard binder";
        host = unsupported(p, what, kw->line);
    } else {
        name = id(p);
    }
    n = host ? host : mk(p, S_DECL, kw->line);
    n->flag = tokis(kw, "var");
    n->s = name ? name : what;
    if (accept(p, ":"))
        n->a = type_(p);
    if (semi) {
        if (accept(p, "="))
            n->b = expr(p);
        expect(p, ";");
    } else {
        expect(p, "=");
        n->b = expr(p);
    }
    return n;
}

static Node *decl_stmt(Parser *p, const Tok *kw)
{
    return decl_core(p, kw, 1);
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

/* `decreases ( expr )` after a loop head, or NULL (a measure is gated, not modelled). */
static Node *decreases(Parser *p)
{
    Node *e;

    if (!tokis(peek(p), "decreases") || !tokis(peek1(p), "("))
        return NULL;
    take(p);
    expect(p, "(");
    e = expr(p);
    expect(p, ")");
    return e;
}

/* A loop with a `decreases` clause is gated whole (the measure is verified by the proof tools). */
static Node *with_measure(Parser *p, Node *loop, Node *dec, int line)
{
    Node *u;

    if (!dec)
        return loop;
    u = unsupported(p, "decreases", line);
    u->a = loop;
    u->b = dec;
    return u;
}

/* place assign_op expr, the operator not yet taken; `semi` 1 expects the ";". */
static Node *assign_rest(Parser *p, Node *lhs, int semi)
{
    const Tok *op = take(p);
    Node *n = mk(p, S_ASSIGN, op->line);

    n->s = text(p, op);
    n->a = lhs;
    n->b = expr(p);
    if (semi)
        expect(p, ";");
    return n;
}

/* for_init / for_step: a place assignment, with the operator required. */
static Node *for_assign(Parser *p)
{
    Node *lhs = lhs_expr(p);

    if (!is_assign_op(peek(p)))
        unexpected(p, peek(p), "an assignment operator");
    return assign_rest(p, lhs, 0);
}

/* for ( [init] ; [cond] ; [step] ) [decreases] block: gated "C-style for" (a: init, c: cond,
   list: step, b: body). */
static Node *cfor_stmt(Parser *p, int line)
{
    Node *n = unsupported(p, "C-style for", line);
    Node *dec;
    const Tok *t;

    expect(p, "(");
    t = peek(p);
    if (tokis(t, "const") || tokis(t, "var"))
        n->a = decl_core(p, t, 0);
    else if (!tokis(t, ";"))
        n->a = for_assign(p);
    expect(p, ";");
    if (!tokis(peek(p), ";"))
        n->c = expr(p);
    expect(p, ";");
    if (!tokis(peek(p), ")"))
        list_push(p->ar, &n->list, for_assign(p));
    expect(p, ")");
    dec = decreases(p);
    n->b = block(p);
    return with_measure(p, n, dec, line);
}

/* for ident in lo..hi is S_FOR; `..=` and `for x in expr` (iterator) are gated around it. */
static Node *for_stmt(Parser *p, int line)
{
    Node *n, *u = NULL, *dec;

    if (tokis(peek(p), "("))
        return cfor_stmt(p, line);
    n = mk(p, S_FOR, line);
    n->s = id(p);
    expect(p, "in");
    n->a = head_expr(p);
    if (accept(p, "..")) {
        n->c = head_expr(p);
    } else if (accept(p, "..=")) {
        u = unsupported(p, "inclusive range for", line);
        n->c = head_expr(p);
    } else {
        u = unsupported(p, "for over an iterator", line);
    }
    dec = decreases(p);
    n->b = block(p);
    if (u)
        u->a = n;
    return with_measure(p, u ? u : n, dec, line);
}

static Node *while_stmt(Parser *p, int line)
{
    Node *n = mk(p, S_WHILE, line);
    Node *dec;

    n->a = head_expr(p);
    dec = decreases(p);
    n->b = block(p);
    return with_measure(p, n, dec, line);
}

/* when ( const_expr ) block [ else ( when_form | block ) ]; the nested when is wrapped in a block. */
static Node *when_stmt(Parser *p, int line)
{
    Node *n = mk(p, S_WHEN, line);

    take(p);
    expect(p, "(");
    n->a = expr(p);
    expect(p, ")");
    need_balanced(p, "when");
    n->b = block(p);
    if (accept(p, "else")) {
        if (tokis(peek(p), "when") && tokis(peek1(p), "(")) {
            Node *w = mk(p, S_BLOCK, peek(p)->line);

            list_push(p->ar, &w->list, when_stmt(p, peek(p)->line));
            n->c = w;
        } else {
            need_balanced(p, "when");
            n->c = block(p);
        }
    }
    return n;
}

/* defer, scope, goto and asm: parsed in full, gated as X_UNSUPPORTED named after the statement. */
static Node *gated_stmt(Parser *p, const Tok *t)
{
    Node *n;

    if (tokis(t, "defer")) {
        take(p);
        n = unsupported(p, "defer", t->line);
        if (accept(p, "(")) {
            n->a = mk(p, E_ID, peek(p)->line);
            n->a->s = id(p);
            expect(p, ")");
        }
        n->b = block(p);
        return n;
    }
    if (tokis(t, "scope")) {
        take(p);
        n = unsupported(p, "scope", t->line);
        if (tokis(peek(p), "timeout") && tokis(peek1(p), "(")) {
            take(p);
            expect(p, "(");
            n->a = expr(p);
            expect(p, ")");
        }
        n->b = block(p);
        return n;
    }
    if (tokis(t, "goto")) {
        take(p);
        n = unsupported(p, "goto", t->line);
        n->a = mk(p, E_ID, peek(p)->line);
        n->a->s = id(p);
        expect(p, ";");
        return n;
    }
    take(p);
    n = unsupported(p, "asm", t->line);
    expect(p, "(");
    if (peek(p)->kind != TK_STR)
        unexpected(p, peek(p), "a string literal");
    list_push(p->ar, &n->list, mk(p, E_STR, peek(p)->line));
    n->list.v[0]->s = text(p, take(p));
    while (accept(p, ","))
        list_push(p->ar, &n->list, expr(p));
    expect(p, ")");
    expect(p, ";");
    return n;
}

/* A named item inside a block (grammar.md 2.6 `item`); local items are not modelled. */
static int item_start(Parser *p, const Tok *t)
{
    if (tokis(t, "fn") || tokis(t, "struct") || tokis(t, "enum") || tokis(t, "union") ||
        tokis(t, "type") || tokis(t, "extern") || tokis(t, "pub") || tokis(t, "use"))
        return 1;
    if (tokis(t, "unsafe") && (tokis(peek1(p), "fn") || tokis(peek1(p), "extern")))
        return 1;
    return (tokis(t, "requirement") || tokis(t, "satisfy") || tokis(t, "law")) &&
           peek1(p)->kind == TK_ID && !is_reserved(peek1(p));
}

static Node *stmt(Parser *p)
{
    const Tok *t = peek(p);
    Node *n;
    Node *lhs;

    foreign_word(p, t);
    if (tokis(t, "when") && tokis(peek1(p), "("))
        return when_stmt(p, t->line);
    if (tokis(t, "select") && tokis(peek1(p), "{")) {
        take(p);
        n = select_expr(p, t);
        accept(p, ";");
        return n;
    }
    if (tokis(t, ";")) {
        take(p);
        return mk(p, S_BLOCK, t->line);
    }
    if (tokis(t, "{"))
        return block(p);
    if (tokis(t, "for")) {
        take(p);
        return for_stmt(p, t->line);
    }
    if (tokis(t, "const") || tokis(t, "var"))
        return decl_stmt(p, t);
    if (tokis(t, "return")) {
        take(p);
        n = mk(p, S_RETURN, t->line);
        if (!accept(p, ";")) {
            n->a = expr(p);
            expect(p, ";");
        }
        return n;
    }
    if (tokis(t, "break") || tokis(t, "continue")) {
        int brk = tokis(t, "break");

        take(p);
        if (!tokis(peek(p), ";")) {
            n = unsupported(p, brk ? "labelled break" : "labelled continue", t->line);
            n->a = mk(p, E_ID, peek(p)->line);
            n->a->s = id(p);
            expect(p, ";");
            return n;
        }
        take(p);
        return mk(p, brk ? S_BREAK : S_CONTINUE, t->line);
    }
    if (tokis(t, "defer") || tokis(t, "scope") || tokis(t, "goto") || tokis(t, "asm"))
        return gated_stmt(p, t);
    if (tokis(t, "while")) {
        take(p);
        return while_stmt(p, t->line);
    }
    if (tokis(t, "if")) {
        take(p);
        return if_stmt(p, t->line);
    }
    if (tokis(t, "match")) {
        take(p);
        return match_stmt(p, t->line);
    }
    if (tokis(t, "unsafe") && tokis(peek1(p), "{")) {
        take(p);
        n = mk(p, S_UNSAFE, t->line);
        n->a = block(p);
        return n;
    }
    if (item_start(p, t)) {
        n = unsupported(p, "local item", t->line);
        n->a = item(p);
        return n;
    }
    if (t->kind == TK_ID && !is_reserved(t) && tokis(peek1(p), ":")) {
        const Tok *nx = &p->t.v[p->i + 2 < p->t.n ? p->i + 2 : p->i + 1];
        int loop = tokis(nx, "while") || tokis(nx, "for");

        take(p);
        take(p);
        n = unsupported(p, loop ? "loop label" : "label", t->line);
        n->a = mk(p, E_ID, t->line);
        n->a->s = text(p, t);
        n->b = stmt(p);
        return n;
    }
    lhs = lhs_expr(p);
    if (is_assign_op(peek(p)))
        return assign_rest(p, lhs, 1);
    n = mk(p, S_EXPR, t->line);
    n->a = lhs;
    if (tokis(peek(p), "}")) {
        n->flag = 2;
        return n;
    }
    expect(p, ";");
    return n;
}

/* ---- items -------------------------------------------------------------- */

static Tok *peekn(Parser *p, size_t k)
{
    size_t i = p->i + k;

    return &p->t.v[i < p->t.n ? i : p->t.n - 1];
}

/* The first part of a signature the back end does not model: fn->c is an X_UNSUPPORTED marker
   named after it (ast_gate reports that name); later parts are details in c->list. */
static Node *sig_mark(Parser *p, Node *fn, const char *what, int line)
{
    if (!fn->c)
        fn->c = unsupported(p, what, line);
    return fn->c;
}

static char *dotted(Parser *p)
{
    char buf[256];
    size_t n = 0;

    for (;;) {
        const Tok *t = expect_id(p);

        if (n + t->len + 2 >= sizeof buf)
            fail(p, t->line, "path too long");
        memcpy(buf + n, t->p, t->len);
        n += t->len;
        if (!accept(p, "."))
            break;
        buf[n++] = '.';
    }
    return arena_strndup(p->ar, buf, n);
}

static Node *type_list_into(Parser *p, Node *n)
{
    expect(p, "(");
    list_push(p->ar, &n->list, type_(p));
    while (accept(p, ",")) {
        if (tokis(peek(p), ")"))
            break;
        list_push(p->ar, &n->list, type_(p));
    }
    expect(p, ")");
    return n;
}

/* One generic parameter (grammar.md 2.2): `T: type`, `a: lifetime [+ b]`, `const N: T`. */
static Node *gparam(Parser *p, int *bounds)
{
    Node *pa = mk(p, I_PARAM, peek(p)->line);

    if (accept(p, "const")) {
        pa->flag = 1;
        pa->s = id(p);
        expect(p, ":");
        pa->a = type_(p);
        return pa;
    }
    pa->s = id(p);
    expect(p, ":");
    if (tokis(peek(p), "type")) {
        pa->a = mk(p, T_NAME, take(p)->line);
        pa->a->s = "type";
    } else if (tokis(peek(p), "lifetime")) {
        pa->a = mk(p, T_LIFETIME, take(p)->line);
        while (accept(p, "+")) {
            Node *b = mk(p, T_LIFE, peek(p)->line);

            b->s = id(p);
            list_push(p->ar, &pa->a->list, b);
            if (bounds)
                *bounds = 1;
        }
    } else {
        unexpected(p, peek(p), "'type' or 'lifetime'");
    }
    return pa;
}

static Node *generic_params(Parser *p, const char *what)
{
    Node *g = mk(p, I_GENERICS, peek(p)->line);

    g->s = what;
    expect(p, "(");
    for (;;) {
        list_push(p->ar, &g->list, gparam(p, NULL));
        if (!accept(p, ","))
            break;
        if (tokis(peek(p), ")"))
            break;
    }
    expect(p, ")");
    return g;
}

static Node *where_clause(Parser *p)
{
    Node *w = mk(p, I_WHERE, take(p)->line);

    do {
        Node *c = mk(p, I_CONSTRAINT, peek(p)->line);

        if (peek(p)->kind == TK_ID && tokis(peek1(p), ":")) {
            Node *t = mk(p, T_NAME, peek(p)->line);

            t->s = id(p);
            take(p);
            c->s = dotted(p);
            list_push(p->ar, &c->list, t);
        } else {
            c->s = dotted(p);
            type_list_into(p, c);
        }
        list_push(p->ar, &w->list, c);
    } while (accept(p, ","));
    return w;
}

static Node *name_node(Parser *p, Kind k, const Tok *t)
{
    Node *n = mk(p, k, t->line);

    n->s = text(p, t);
    return n;
}

static Node *test_domain(Parser *p)
{
    Node *d;

    if (tokis(peek(p), "all") && tokis(peek1(p), "(") && tokis(peekn(p, 2), ")")) {
        d = mk(p, E_CALL, peek(p)->line);
        d->a = name_node(p, E_ID, take(p));
        take(p);
        take(p);
        return d;
    }
    if (tokis(peek(p), "sample") && tokis(peek1(p), "(")) {
        d = mk(p, E_CALL, peek(p)->line);
        d->a = name_node(p, E_ID, take(p));
        take(p);
        list_push(p->ar, &d->list, expr(p));
        expect(p, ")");
        return d;
    }
    d = mk(p, E_SLICE, peek(p)->line);
    d->b = expr(p);
    if (tokis(peek(p), "..="))
        d->s = "..=";
    else if (tokis(peek(p), ".."))
        d->s = "..";
    else
        unexpected(p, peek(p), "'..', '..=', 'all()' or 'sample(n)' in a test domain");
    take(p);
    d->c = expr(p);
    return d;
}

/* discharge = proof [(id)] | test(domain) | assume("..") | check(id) */
static Node *discharge(Parser *p)
{
    const Tok *w = peek(p);
    Node *d = mk(p, I_DISCHARGE, w->line);

    if (tokis(w, "proof")) {
        take(p);
        d->s = "proof";
        if (accept(p, "(")) {
            d->a = name_node(p, E_ID, expect_id(p));
            expect(p, ")");
        }
    } else if (tokis(w, "test")) {
        take(p);
        d->s = "test";
        expect(p, "(");
        d->a = test_domain(p);
        expect(p, ")");
    } else if (tokis(w, "assume")) {
        take(p);
        d->s = "assume";
        expect(p, "(");
        if (peek(p)->kind != TK_STR)
            unexpected(p, peek(p), "a string literal");
        d->a = name_node(p, E_STR, take(p));
        expect(p, ")");
    } else if (tokis(w, "check")) {
        take(p);
        d->s = "check";
        expect(p, "(");
        d->a = name_node(p, E_ID, expect_id(p));
        expect(p, ")");
    } else {
        unexpected(p, w, "a discharge: proof, test(...), assume(\"...\") or check(id)");
    }
    return d;
}

static Node *contract(Parser *p, Node *fn)
{
    const Tok *w = take(p);
    Node *c = mk(p, I_CONTRACT, w->line);

    c->s = text(p, w);
    if (tokis(w, "by")) {
        c->a = discharge(p);
        sig_mark(p, fn, "contract by", w->line);
    } else {
        expect(p, "(");
        c->a = expr(p);
        expect(p, ")");
        sig_mark(p, fn, tokis(w, "requires") ? "contract requires" : "contract ensures", w->line);
    }
    list_push(p->ar, &fn->c->list, c);
    return c;
}

/* `[var] ident [: type]` and the generic parameters `T: type`, `a: lifetime [+ b]` in a signature. */
static void param_rest(Parser *p, Node *fn, Node *pa)
{
    if (accept(p, "var")) {
        pa->flag = 2;
        sig_mark(p, fn, "var parameter", pa->line);
    }
    pa->s = id(p);
    if (!accept(p, ":")) {
        sig_mark(p, fn, "parameter without type", pa->line);
    } else if (tokis(peek(p), "type")) {
        pa->a = mk(p, T_NAME, take(p)->line);
        pa->a->s = "type";
        sig_mark(p, fn, "generic function", pa->line);
    } else if (tokis(peek(p), "lifetime")) {
        pa->a = mk(p, T_LIFETIME, take(p)->line);
        while (accept(p, "+")) {
            Node *b = mk(p, T_LIFE, peek(p)->line);

            b->s = id(p);
            list_push(p->ar, &pa->a->list, b);
            sig_mark(p, fn, "lifetime bound", pa->line);
        }
    } else {
        pa->a = type_(p);
    }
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
               is required, as in C. Whether the declaration is foreign is checked by fn_decl. */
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
        if (tokis(peek(p), "const")) {
            pa = gparam(p, NULL);
            sig_mark(p, fn, "generic function", pa->line);
        } else {
            pa = mk(p, I_PARAM, peek(p)->line);
            param_rest(p, fn, pa);
        }
        list_push(p->ar, &fn->list, pa);
        if (!accept(p, ","))
            break;
        if (tokis(peek(p), ")"))
            break;
    }
    expect(p, ")");
}

/* fn_sig = ( [params] ) [-> type] [where_clause] {contract}; `->` is required for comptime fn. */
static void fn_sig(Parser *p, Node *fn)
{
    const Tok *t;

    params(p, fn);
    if (accept(p, "->")) {
        fn->a = type_(p);
    } else if (fn->ct) {
        unexpected(p, peek(p), "'->'");
    } else {
        fn->a = mk(p, T_NAME, peek(p)->line);
        fn->a->s = "void";
    }
    if (tokis(peek(p), "where") && peek1(p)->kind == TK_ID) {
        Node *w = where_clause(p);

        sig_mark(p, fn, "where clause", w->line);
        list_push(p->ar, &fn->c->list, w);
    }
    for (;;) {
        t = peek(p);
        if (tokis(t, "by") || ((tokis(t, "requires") || tokis(t, "ensures")) && tokis(peek1(p), "(")))
            contract(p, fn);
        else
            break;
    }
}

static void fields(Parser *p, Node *n)
{
    expect(p, "{");
    while (!accept(p, "}")) {
        Node *f = mk(p, I_FIELD, peek(p)->line);

        f->pub = accept(p, "pub");
        f->s = id(p);
        expect(p, ":");
        f->a = type_(p);
        list_push(p->ar, &n->list, f);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
}

/* [generic_params] [where_clause] of a struct, enum or union: a: I_GENERICS, b: I_WHERE. A where
   clause without generic parameters is gated by c ("where clause"; generics gate through a). */
static void generic_head(Parser *p, Node *n, const char *what)
{
    if (tokis(peek(p), "("))
        n->a = generic_params(p, what);
    if (tokis(peek(p), "where") && peek1(p)->kind == TK_ID) {
        n->b = where_clause(p);
        if (!n->a)
            n->c = unsupported(p, "where clause", n->b->line);
    }
}

static Node *struct_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_STRUCT, kw->line);
    n->s = id(p);
    generic_head(p, n, "generic struct");
    fields(p, n);
    return n;
}

static Node *union_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_UNION, kw->line);
    n->s = id(p);
    generic_head(p, n, "generic union");
    fields(p, n);
    return n;
}

static Node *enum_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_ENUM, kw->line);
    n->s = id(p);
    generic_head(p, n, "generic enum");
    expect(p, "{");
    while (!accept(p, "}")) {
        Node *v = mk(p, I_VARIANT, peek(p)->line);

        v->s = id(p);
        if (accept(p, "(")) {
            list_push(p->ar, &v->list, type_(p));
            while (accept(p, ",")) {
                if (tokis(peek(p), ")"))
                    break;
                list_push(p->ar, &v->list, type_(p));
            }
            expect(p, ")");
        }
        list_push(p->ar, &n->list, v);
        if (!accept(p, ",")) {
            expect(p, "}");
            break;
        }
    }
    return n;
}

/* `type Name [generic_params] = type;` */
static Node *typedef_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_TYPEDEF, kw->line);
    n->s = id(p);
    if (tokis(peek(p), "("))
        n->a = generic_params(p, "generic type alias");
    expect(p, "=");
    n->b = type_(p);
    expect(p, ";");
    return n;
}

/* `var name: type [= expr];` at top level */
static Node *var_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_VAR, kw->line);
    n->s = id(p);
    expect(p, ":");
    n->a = type_(p);
    if (accept(p, "="))
        n->b = expr(p);
    expect(p, ";");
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
        n->c->b = head_expr(p);
        expect(p, "..");
        n->c->c = head_expr(p);
    }
    expect(p, "{");
    n->b = expr(p);
    expect(p, "}");
    return n;
}

/* grammar.md law: `law name(params) -> prop by discharge;`; in a requirement the `by` part is
   absent, in a satisfy the signature is absent (both done by the callers). */
static Node *law_decl(Parser *p, const Tok *kw, int in_req)
{
    Node *n;

    take(p);
    n = mk(p, I_LAWDECL, kw->line);
    n->s = id(p);
    params(p, n);
    if (n->variadic)
        fail(p, kw->line, "'...' is allowed only in a foreign declaration");
    expect(p, "->");
    n->a = expr(p);
    if (!in_req) {
        expect(p, "by");
        n->b = discharge(p);
    }
    expect(p, ";");
    return n;
}

/* grammar.md theorem: `theorem name(params) -> prop [by discharge] (; | block);`.
   Surface syntax only: a body (or `by proof`) desugars to the canonical law
   plus a compile-time proof def; the prototype gates the law record as
   unsupported, as it does for `law`. */
static Node *theorem_decl(Parser *p, const Tok *kw, int in_req)
{
    Node *law = mk(p, I_LAWDECL, kw->line);
    Node *fn;
    Node *g;

    take(p);
    law->s = id(p);
    params(p, law);
    if (law->variadic)
        fail(p, kw->line, "'...' is allowed only in a foreign declaration");
    expect(p, "->");
    law->a = expr(p);
    if (tokis(peek(p), "by")) {
        take(p);
        law->b = discharge(p);
    } else if (in_req && tokis(peek(p), ";")) {
        law->b = NULL;
    } else if (!tokis(peek(p), "{")) {
        law->b = NULL;                  /* open theorem */
    }
    if (!tokis(peek(p), "{")) {
        expect(p, ";");
        return law;
    }
    if (law->b && strcmp(law->b->s, "proof") != 0)
        failc(p, 515, kw->line, "a theorem with a body must be discharged 'by proof'");
    fn = mk(p, I_FN, kw->line);
    fn->ct = 1;
    fn->s = law->s;
    fn->a = law->a;
    fn->list = law->list;
    fn->b = fn_body(p);
    g = mk(p, I_PROGRAM, kw->line);
    list_push(p->ar, &g->list, law);
    list_push(p->ar, &g->list, fn);
    return g;
}

static Node *items_block(Parser *p)
{
    Node *b = mk(p, I_PROGRAM, peek(p)->line);

    expect(p, "{");
    while (!accept(p, "}"))
        push_item(p, &b->list, item(p));
    return b;
}

static Node *requirement_item(Parser *p, const Tok *kw)
{
    Node *n;

    take(p);
    n = mk(p, I_REQ, kw->line);
    n->s = id(p);
    n->a = generic_params(p, "requirement");
    if (tokis(peek(p), "where"))
        n->b = where_clause(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        const Tok *m = peek(p);

        if (tokis(m, "fn")) {
            Node *f = mk(p, I_EXTERN, m->line);

            take(p);
            f->s = id(p);
            fn_sig(p, f);
            if (f->variadic)
                fail(p, m->line, "'...' is allowed only in a foreign declaration");
            expect(p, ";");
            list_push(p->ar, &n->list, f);
        } else if (tokis(m, "law")) {
            list_push(p->ar, &n->list, law_decl(p, m, 1));
        } else if (tokis(m, "theorem")) {
            list_push(p->ar, &n->list, theorem_decl(p, m, 1));
        } else {
            unexpected(p, m, "'fn', 'theorem' or 'law' in a requirement");
        }
    }
    return n;
}

static int satisfy_ahead(Parser *p, size_t k)
{
    const Tok *n = peekn(p, k + 1);

    if (!tokis(peekn(p, k), "satisfy"))
        return 0;
    return n->kind == TK_ID ||
           (tokis(n, "(") && peekn(p, k + 2)->kind == TK_ID && tokis(peekn(p, k + 3), ":"));
}

static Node *satisfy_item(Parser *p, const Tok *kw)
{
    Node *n = mk(p, I_SATISFY, kw->line);
    Node *c;

    n->flag = accept(p, "unsafe");
    expect(p, "satisfy");
    if (tokis(peek(p), "("))
        n->a = generic_params(p, "generic satisfy");
    c = mk(p, I_CONSTRAINT, peek(p)->line);
    c->s = dotted(p);
    type_list_into(p, c);
    n->c = c;
    if (tokis(peek(p), "where"))
        n->b = where_clause(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        const Tok *m = peek(p);

        if (tokis(m, "const")) {
            Node *k = mk(p, I_CONST, take(p)->line);

            k->s = id(p);
            expect(p, "=");
            k->b = expr(p);
            expect(p, ";");
            list_push(p->ar, &n->list, k);
        } else if (tokis(m, "law") || tokis(m, "theorem")) {
            Node *l = mk(p, I_LAWDECL, take(p)->line);

            l->s = id(p);
            expect(p, "by");
            l->b = discharge(p);
            expect(p, ";");
            list_push(p->ar, &n->list, l);
        } else if (tokis(m, "requires") || tokis(m, "ensures")) {
            Node *k = mk(p, I_CONTRACT, take(p)->line);

            k->s = text(p, m);
            expect(p, "by");
            k->a = discharge(p);
            expect(p, ";");
            list_push(p->ar, &n->list, k);
        } else {
            unexpected(p, m, "'const', 'law', 'requires' or 'ensures' in a satisfy");
        }
    }
    return n;
}

/* At `(` of `fn Name(...)`: a generic type head iff the matching `)` is followed by `.`. */
static int close_dot(Parser *p, size_t k)
{
    int lvl = 0;

    for (size_t i = p->i + k; i < p->t.n; i++) {
        const Tok *t = &p->t.v[i];

        if (t->kind == TK_EOF)
            return 0;
        if (tokis(t, "("))
            lvl++;
        else if (tokis(t, ")") && --lvl == 0)
            return i + 1 < p->t.n && tokis(&p->t.v[i + 1], ".");
    }
    return 0;
}

/* A function declaration, with a body (SafeC function) or without one (foreign, I_EXTERN). In an
 * extern block (in_extern) every function is unsafe to call and has no body (spec 13.3). A method
 * `fn Type[(params)].name` returns an I_METHOD. */
static Node *fn_decl(Parser *p, int in_extern)
{
    const Tok *start = peek(p);
    Node *n = mk(p, I_FN, start->line);
    Node *head = NULL;

    if (tokis(peek(p), "comptime") && tokis(peek1(p), "fn")) {
        take(p);
        n->ct = 1;
    }
    n->flag = accept(p, "unsafe") || in_extern;
    expect(p, "fn");
    if (n->ct) {
        /* comptime fn name(...) */
    } else if (accept(p, "@")) {
        n->ct = 1;
    } else if (!in_extern && peek(p)->kind == TK_ID &&
               (tokis(peek1(p), ".") || (tokis(peek1(p), "(") && close_dot(p, 1)))) {
        head = mk(p, I_METHOD, start->line);
        head->s = id(p);
        if (tokis(peek(p), "("))
            head->a = generic_params(p, "generic method");
        expect(p, ".");
        head->b = n;
    }
    n->s = id(p);
    fn_sig(p, n);
    if (head) {
        if (!tokis(peek(p), "{"))
            fail(p, peek(p)->line, "a method needs a body");
        n->b = fn_body(p);
        return head;
    }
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
    n->b = fn_body(p);
    return n;
}

static Node *fn_item(Parser *p)
{
    return fn_decl(p, 0);
}

/* `extern [ "abi" ] { fn ...; type Name; ... }` (spec 13.3): the only grouping form for foreign
 * functions. Returned as an I_PROGRAM of I_EXTERN items; push_item splices them into the
 * enclosing list. */
static Node *extern_block(Parser *p)
{
    Node *g = mk(p, I_PROGRAM, peek(p)->line);

    take(p);
    if (peek(p)->kind == TK_STR)
        take(p);
    expect(p, "{");
    while (!accept(p, "}")) {
        if (tokis(peek(p), "type")) {
            Node *t = mk(p, I_FOREIGN_TYPE, take(p)->line);

            t->s = id(p);
            expect(p, ";");
            list_push(p->ar, &g->list, t);
            continue;
        }
        if (!tokis(peek(p), "fn") && !tokis(peek(p), "unsafe"))
            unexpected(p, peek(p), "'fn' in an extern block");
        list_push(p->ar, &g->list, fn_decl(p, 1));
    }
    return g;
}

/* `pub extern "C" fn name sig block` */
static Node *export_fn(Parser *p)
{
    Node *n = mk(p, I_EXPORT, take(p)->line);
    Node *f;

    if (peek(p)->kind != TK_STR)
        unexpected(p, peek(p), "an ABI string after 'extern'");
    n->b = name_node(p, E_STR, take(p));
    if (!tokis(peek(p), "fn"))
        unexpected(p, peek(p), "'fn' (an exported function; extern blocks cannot be 'pub')");
    f = fn_decl(p, 0);
    if (f->kind != I_FN)
        fail(p, f->line, "an exported function needs a body");
    n->a = f;
    n->s = f->s;
    return n;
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

/* `pragma(name[(args)])`; the caller decides about the `;` of a file pragma. */
static Node *pragma_(Parser *p)
{
    const Tok *kw = take(p);
    Node *n = mk(p, I_PRAGMA, kw->line);
    const Tok *nm;
    char buf[96];

    expect(p, "(");
    nm = expect_id(p);
    snprintf(buf, sizeof buf, "pragma(%.*s)", (int)nm->len, nm->p);
    n->s = arena_strndup(p->ar, buf, strlen(buf));
    if (accept(p, "(")) {
        list_push(p->ar, &n->list, expr(p));
        while (accept(p, ","))
            list_push(p->ar, &n->list, expr(p));
        expect(p, ")");
    }
    expect(p, ")");
    return n;
}

/* import_path: a string, a bare path `std/io` or `fcntl.h` (ident then `/ . -` ident, at least one
   `/` or `.`), or an expression (a lone name, `a-b`). At `(`. */
static int bare_path_ahead(Parser *p, size_t k)
{
    int sep = 0;

    if (peekn(p, k)->kind != TK_ID)
        return 0;
    for (k++;; k += 2) {
        const Tok *t = peekn(p, k);

        if (tokis(t, ")"))
            return sep;
        if (!tokis(t, "/") && !tokis(t, ".") && !tokis(t, "-"))
            return 0;
        if (peekn(p, k + 1)->kind != TK_ID)
            return 0;
        sep |= tokis(t, "/") || tokis(t, ".");
    }
}

static Node *import_call(Parser *p)
{
    const Tok *w = take(p);
    Node *c = mk(p, E_CALL, w->line);

    c->a = name_node(p, E_ID, w);
    expect(p, "(");
    if (bare_path_ahead(p, 0)) {
        char buf[256];
        size_t n = 0;
        Node *s = mk(p, E_STR, peek(p)->line);

        buf[n++] = '"';
        while (!tokis(peek(p), ")")) {
            const Tok *t = take(p);

            if (n + t->len + 2 >= sizeof buf)
                fail(p, t->line, "import path too long");
            memcpy(buf + n, t->p, t->len);
            n += t->len;
        }
        buf[n++] = '"';
        s->s = arena_strndup(p->ar, buf, n);
        list_push(p->ar, &c->list, s);
    } else {
        list_push(p->ar, &c->list, expr(p));
    }
    expect(p, ")");
    return c;
}

static int pubable(Parser *p, const Tok *t)
{
    static const char *const W[] = {"const", "var", "struct", "enum", "union", "type", "fn", "law", "theorem", "macro", NULL};

    for (int i = 0; W[i]; i++)
        if (tokis(t, W[i]))
            return 1;
    if (tokis(t, "unsafe"))
        return tokis(peek1(p), "fn");
    if (tokis(t, "comptime"))
        return tokis(peek1(p), "fn");
    if (tokis(t, "extern"))
        return peek1(p)->kind == TK_STR && tokis(peekn(p, 2), "fn");
    return tokis(t, "requirement") && peek1(p)->kind == TK_ID;
}

/* `macro name(params) -> R { block }`: the checked synonym of comptime fn
   (grammar.md §2.3).  Returns an I_FN with ct set. */
static Node *macro_item(Parser *p)
{
    const Tok *kw = take(p);
    Node *n = mk(p, I_FN, kw->line);

    n->ct = 1;
    n->s = id(p);
    fn_sig(p, n);
    if (n->a && n->a->kind == T_NAME && n->a->s && strcmp(n->a->s, "prop") == 0)
        failc(p, 112, kw->line, "a macro may not return 'prop': write 'theorem' for a proof");
    if (!tokis(peek(p), "{"))
        failc(p, 116, kw->line, "a body-less macro is an intrinsic: write 'comptime fn %s(...) -> ...;' in a compiler-provided unit", n->s);
    n->b = fn_body(p);
    return n;
}

static Node *item_body(Parser *p, int pub)
{
    const Tok *t = peek(p);
    Node *n;

    foreign_word(p, t);
    if (pub && !pubable(p, t))
        fail(p, t->line, "'pub' applies to const, var, struct, enum, union, type, fn, requirement, law "
             "and 'extern \"C\" fn' items");
    if (tokis(t, "when") && tokis(peek1(p), "(")) {
        take(p);
        n = mk(p, I_WHEN, t->line);
        expect(p, "(");
        n->a = expr(p);
        expect(p, ")");
        need_balanced(p, "when");
        n->b = items_block(p);
        if (tokis(peek(p), "else") && tokis(peek1(p), "when")) {
            take(p);
            n->c = mk(p, I_PROGRAM, peek(p)->line);
            list_push(p->ar, &n->c->list, item_body(p, 0));
        } else if (accept(p, "else")) {
            need_balanced(p, "when");
            n->c = items_block(p);
        }
        return n;
    }
    if (tokis(t, "use")) {
        take(p);
        n = mk(p, I_IMPORT, t->line);
        n->s = id(p);
        expect(p, "=");
        if (!tokis(peek(p), "include") && !tokis(peek(p), "cinclude"))
            unexpected(p, peek(p), "'include' or 'cinclude'");
        n->a = import_call(p);
        expect(p, ";");
        return n;
    }
    if ((tokis(t, "include") || tokis(t, "cinclude")) && tokis(peek1(p), "(") && bare_path_ahead(p, 2)) {
        n = mk(p, I_IMPORT, t->line);
        n->a = import_call(p);
        expect(p, ";");
        return n;
    }
    if (tokis(t, "test") && peek1(p)->kind == TK_STR) {
        take(p);
        n = mk(p, I_TEST, t->line);
        n->s = text(p, take(p));
        n->a = block(p);
        return n;
    }
    if (tokis(t, "requirement") && peek1(p)->kind == TK_ID)
        return requirement_item(p, t);
    if (satisfy_ahead(p, 0) || (tokis(t, "unsafe") && satisfy_ahead(p, 1)))
        return satisfy_item(p, t);
    if (tokis(t, "const")) {
        take(p);
        n = mk(p, I_CONST, t->line);
        n->s = id(p);
        if (accept(p, ":"))
            n->a = type_(p);
        else
            n->c = unsupported(p, "const without type", t->line);
        expect(p, "=");
        n->b = expr(p);
        expect(p, ";");
        return n;
    }
    if (tokis(t, "var"))
        return var_item(p, t);
    if (tokis(t, "struct"))
        return struct_item(p, t);
    if (tokis(t, "enum"))
        return enum_item(p, t);
    if (tokis(t, "union"))
        return union_item(p, t);
    if (tokis(t, "type"))
        return typedef_item(p, t);
    if (tokis(t, "law"))
        return tokis(peekn(p, 2), "over") ? law_item(p, t) : law_decl(p, t, 0);
    if (tokis(t, "theorem") && peek1(p)->kind == TK_ID)
        return theorem_decl(p, t, 0);
    if (tokis(t, "macro") && peek1(p)->kind == TK_ID)
        return macro_item(p);
    if (tokis(t, "extern"))
        return pub ? export_fn(p) : extern_block(p);
    if (t->kind == TK_ID && !is_reserved(t) && (tokis(peek1(p), "(") || tokis(peek1(p), "."))) {
        n = mk(p, I_CALL, t->line);
        n->a = expr(p);
        if (n->a->kind != E_CALL && n->a->kind != X_MCALL)
            fail(p, t->line, "top-level expression must be a compile-time call");
        expect(p, ";");
        if (n->a->kind == X_MCALL || n->a->a->kind != E_ID)
            return unsupported(p, "qualified compile-time call", t->line);
        return n;
    }
    return fn_item(p);
}

/* item = { item_pragma } item_body; a pragma ending in ';' is the file pragma and must come first. */
static Node *item(Parser *p)
{
    Node *g = NULL;
    Node *n;
    int pub;

    while (tokis(peek(p), "pragma") && tokis(peek1(p), "(")) {
        int first = p->i == 0;

        n = pragma_(p);
        if (tokis(peek(p), ";")) {
            if (!first)
                fail(p, n->line, "a pragma ending in ';' is the file pragma and must be the first item; "
                     "an item pragma has no ';' (grammar.md 2.1)");
            take(p);
            n->flag = 1;
            if (strcmp(n->s, "pragma(dynamic)") == 0)
                p->dynamic = 1;
            return n;
        }
        if (!g)
            g = mk(p, I_PROGRAM, n->line);
        list_push(p->ar, &g->list, n);
    }
    pub = accept(p, "pub");
    n = item_body(p, pub);
    n->pub = pub;
    if (!g)
        return n;
    push_item(p, &g->list, n);
    return g;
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
