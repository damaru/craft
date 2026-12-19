/* C99 6.6 integer constant expressions for the C declaration reader
   (cdecl.h, M2f f06).

   An array bound, a bit-field width, an enumerator value and an integer
   macro are all "a constant expression that can be evaluated during
   translation" (C99 6.6).  This file evaluates one over the tokens of such an
   expression, and says so when the tokens are not one.

   The model is deliberately narrow and stated, not guessed:

     * Values are 64-bit.  A subexpression marked unsigned makes the result
       unsigned, which is the C usual arithmetic conversions for the integer
       types this reader accepts.  A width this reader does not take into
       account (a wider signed type's overflow) stays out of the model; a
       narrowing cast is the one C99 6.3.1.3 defines, truncated to the width
       the environment gives and sign-extended or zero-extended according to
       the signedness of the type-name's spelling.
     * A cast is converted only when the environment can size the type: the
       value is truncated to that width and sign-extended or zero-extended.
       A floating constant is accepted only as the immediate operand of a
       cast (C99 6.6p6) and is truncated toward zero (6.3.1.4).
     * `&&`, `||` and `?:` do not evaluate the operand the result does not
       depend on (C99 6.6p3/p4): that operand may hold anything, including
       `1/0`, and the expression still evaluates.
     * `sizeof` and `_Alignof` come from the environment, which owns the
       layout model (cdecl_types.c).  `sizeof expr` is answered only for the
       forms the environment knows (a string literal, a member path, a plain
       name).
     * Comma, assignment, increment, a function call and any other form C99
       6.6 excludes are CICE_NOT_CONST, never an approximation.

   Deliberately not here: the C type model (this file takes no CType), any
   diagnostic, and any notion of a value's declared type.  A caller that needs
   the type of an integer constant expression reads its C type from the
   declaration it sits in. */

#include "cdecl.h"

#include <stdlib.h>
#include <string.h>

typedef struct Ice {
    const CTok *t; uint32_t n, i;
    const CICEEnv *env;
    CICEStatus st;               /* first reason it stopped being constant */
    bool uns;                    /* the value is unsigned */
    bool cast_operand;           /* the operand of a cast: 6.6p6 allows a float */
    int64_t v;
} Ice;

enum { ICE_MAX_DEPTH = 64 };

static const CTok *at(Ice *e) { return e->i < e->n ? &e->t[e->i] : &e->t[e->n]; }

static bool is(Ice *e, const char *s) { return ctok_is(at(e), s); }

static bool take(Ice *e, const char *s) {
    if (!is(e, s))
        return false;
    e->i++;
    return true;
}

static void stop(Ice *e, CICEStatus st) {
    if (e->st == CICE_OK)
        e->st = st;
}

/* ------------------------------------------------------------ usual arith */

static bool arith(Ice *e, int op, int64_t a, bool ua, int64_t b, bool ub,
                  int64_t *out, bool *uo) {
    bool u = ua || ub;

    *uo = u;
    switch (op) {
    case '+': *out = (int64_t)((uint64_t)a + (uint64_t)b); return true;
    case '-': *out = (int64_t)((uint64_t)a - (uint64_t)b); return true;
    case '*': *out = (int64_t)((uint64_t)a * (uint64_t)b); return true;
    case '/':
    case '%':
        if (b == 0) {
            stop(e, CICE_NOT_CONST);   /* C99 6.6p4: not a constant expression */
            return false;
        }
        if (u) {
            *out = op == '/' ? (int64_t)((uint64_t)a / (uint64_t)b)
                             : (int64_t)((uint64_t)a % (uint64_t)b);
        } else {
            if (a == INT64_MIN && b == -1) {
                stop(e, CICE_UNSUPPORTED);
                return false;
            }
            *out = op == '/' ? a / b : a % b;
        }
        return true;
    case '&': *out = a & b; return true;
    case '|': *out = a | b; return true;
    case '^': *out = a ^ b; return true;
    case '<': *out = u ? (uint64_t)a < (uint64_t)b : a < b; *uo = false; return true;
    case '>': *out = u ? (uint64_t)a > (uint64_t)b : a > b; *uo = false; return true;
    case 'L': *out = u ? (uint64_t)a <= (uint64_t)b : a <= b; *uo = false; return true;
    case 'G': *out = u ? (uint64_t)a >= (uint64_t)b : a >= b; *uo = false; return true;
    case 'E': *out = a == b; *uo = false; return true;
    case 'N': *out = a != b; *uo = false; return true;
    case 'l': /* << */
    case 'r': /* >> */
        if (b < 0 || b > 63) {
            stop(e, CICE_NOT_CONST);   /* out-of-range shift: undefined in C */
            return false;
        }
        if (op == 'l')
            *out = (int64_t)((uint64_t)a << (uint64_t)b);
        else
            *out = u ? (int64_t)((uint64_t)a >> (uint64_t)b) : (a >> b);
        return true;
    }
    stop(e, CICE_UNSUPPORTED);
    return false;
}

/* ------------------------------------------------------------- type names */

static bool type_keyword(const CTok *t) {
    static const char *const kw[] = {
        "void", "char", "short", "int", "long", "float", "double", "signed",
        "unsigned", "_Bool", "bool", "struct", "union", "enum", "const",
        "volatile", "restrict", "__signed", "__signed__", "__const",
        "__const__", "__volatile", "__volatile__", "__restrict",
        "__restrict__", "_Complex", "__int128", "__int128_t", "__uint128_t",
        NULL
    };

    for (uint32_t i = 0; kw[i]; i++)
        if (ctok_is(t, kw[i]))
            return true;
    return false;
}

/* True when the type-name `t[0..n)` spells an unsigned integer type or
   _Bool.  The layout callback provides only a width; C99 6.3.1.3's
   conversion to a signed narrow type needs the target's signedness to
   sign-extend the result, so it is read from the type-name's own tokens
   (`unsigned`, `_Bool`, `size_t`, `uintN_t`, ...). */
static bool type_unsigned(const CTok *t, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        if (ctok_is(&t[i], "unsigned") || ctok_is(&t[i], "_Bool") ||
            ctok_is(&t[i], "bool") || ctok_is(&t[i], "__uint128_t"))
            return true;
        if (t[i].kind == CTK_IDENT && t[i].p) {
            const char *s = t[i].p;
            uint32_t k = t[i].n;

            if (k >= 4 && memcmp(s, "uint", 4) == 0)
                return true;
            if ((k == 6 && memcmp(s, "size_t", 6) == 0) ||
                (k == 5 && memcmp(s, "usize", 5) == 0))
                return true;
        }
    }
    return false;
}

/* Is the parenthesised group at the cursor a type-name (a cast) rather than a
   parenthesised expression?  True when it starts with a type keyword, or with
   a name the environment does not know as an enumerator and is followed by
   `*` or `)`.  A wrong answer costs a value, never a crash: the group is then
   skipped and the expression is reported not-constant. */
static bool cast_ahead(Ice *e, uint32_t *after) {
    uint32_t depth = 0, j = e->i;
    const CTok *first;

    if (!ctok_is(&e->t[j], "("))
        return false;
    first = j + 1 < e->n ? &e->t[j + 1] : &e->t[e->n];
    if (!type_keyword(first)) {
        int64_t dummy = 0;

        if (first->kind != CTK_IDENT)
            return false;
        if (e->env && e->env->enumerator &&
            e->env->enumerator(e->env->ctx, first->p, first->n, &dummy, NULL))
            return false;
        if (!(ctok_is(j + 2 < e->n ? &e->t[j + 2] : &e->t[e->n], ")") ||
              ctok_is(j + 2 < e->n ? &e->t[j + 2] : &e->t[e->n], "*")))
            return false;
    }
    for (; j < e->n; j++) {
        if (ctok_is(&e->t[j], "("))
            depth++;
        else if (ctok_is(&e->t[j], ")")) {
            depth--;
            if (depth == 0) {
                *after = j + 1;
                return true;
            }
        }
    }
    return false;
}

/* The token index of the `)` that closes the group opened at e->i. */
static uint32_t group_end(Ice *e) {
    uint32_t depth = 0, j = e->i;

    for (; j < e->n; j++) {
        if (ctok_is(&e->t[j], "(") || ctok_is(&e->t[j], "["))
            depth++;
        else if (ctok_is(&e->t[j], ")") || ctok_is(&e->t[j], "]")) {
            depth--;
            if (depth == 0)
                return j;
        }
    }
    return e->n;
}

/* ---------------------------------------------------------------- parser */

static bool cond(Ice *e, int depth);

static bool primary(Ice *e, int depth) {
    const CTok *t = at(e);

    (void)depth;

    if (e->st != CICE_OK)
        return false;
    switch (t->kind) {
    case CTK_INT:
        e->v = (int64_t)t->ival;
        e->uns = (t->flags & CTF_UNSIGNED) != 0;
        e->i++;
        return true;
    case CTK_CHAR:
        e->v = (int64_t)(int32_t)(uint32_t)t->ival;   /* a C char constant is an int */
        e->uns = false;
        e->i++;
        return true;
    case CTK_FLOAT: {
        /* C99 6.6p6: a floating constant is allowed only as the immediate
           operand of a cast in an integer constant expression.  The cast
           that follows converts it to its integer type; truncation toward
           zero is part of that conversion (C99 6.3.1.4). */
        char buf[64];
        char *end = NULL;
        double d;

        if (!e->cast_operand) {
            stop(e, CICE_UNSUPPORTED);                 /* not an integer expression */
            return false;
        }
        if (t->n == 0 || t->n >= sizeof buf) {
            stop(e, CICE_UNSUPPORTED);
            return false;
        }
        memcpy(buf, t->p, t->n);
        buf[t->n] = 0;
        d = strtod(buf, &end);
        if (end == buf ||
            (*end && !((*end == 'f' || *end == 'F' || *end == 'l' || *end == 'L') &&
                       end[1] == 0)) ||
            !(d >= -9223372036854775808.0 && d < 9223372036854775808.0)) {
            stop(e, CICE_UNSUPPORTED);
            return false;
        }
        e->v = (int64_t)d;
        e->uns = false;
        e->i++;
        return true;
    }
    case CTK_IDENT: {
        int64_t v = 0;
        bool uns = false;
        if (ctok_is(t, "sizeof") || ctok_is(t, "_Alignof") ||
            ctok_is(t, "__alignof__") || ctok_is(t, "__alignof")) {
            bool align = !ctok_is(t, "sizeof");
            uint32_t size = 0, al = 0;

            e->i++;
            if (is(e, "(")) {
                uint32_t end = group_end(e);
                const CTok *first = e->i + 1 < e->n ? &e->t[e->i + 1] : NULL;

                /* `sizeof (T)` when the group names a type, `sizeof (e)` when
                   it does not. */
                if (first && (type_keyword(first) || first->kind == CTK_IDENT)) {
                    uint32_t inner = e->i + 1, n = end - inner;

                    if (e->env && e->env->type_layout &&
                        e->env->type_layout(e->env->ctx, &e->t[inner], n, &size, &al)) {
                        e->v = align ? al : size;
                        e->uns = true;
                        e->i = end < e->n ? end + 1 : e->n;
                        return true;
                    }
                }
                if (!align && e->env && e->env->sizeof_expr) {
                    uint32_t inner = e->i + 1;
                    uint32_t n = end > inner ? end - inner : 0;
                    uint64_t out = 0;

                    /* The operand is the group's contents, not the
                       parentheses: `sizeof("abc")` and `sizeof(abc)` ask the
                       environment about `"abc"` / `abc`. */
                    if (e->env->sizeof_expr(e->env->ctx, &e->t[inner], n, &out)) {
                        e->v = (int64_t)out;
                        e->uns = true;
                        e->i = end < e->n ? end + 1 : e->n;
                        return true;
                    }
                }
                stop(e, CICE_NOT_CONST);
                return false;
            }
            /* sizeof applied to a unary-expression: give the tokens to the
               environment, without trying to model the operand here. */
            if (!align && e->env && e->env->sizeof_expr) {
                uint32_t j = e->i, depth2 = 0;
                uint64_t out = 0;

                while (j < e->n) {
                    if (ctok_is(&e->t[j], "(") || ctok_is(&e->t[j], "["))
                        depth2++;
                    else if (ctok_is(&e->t[j], ")") || ctok_is(&e->t[j], "]")) {
                        if (depth2 == 0)
                            break;
                        depth2--;
                    } else if (depth2 == 0 && j > e->i &&
                               (ctok_is(&e->t[j], "+") || ctok_is(&e->t[j], "-") ||
                                ctok_is(&e->t[j], "*") || ctok_is(&e->t[j], "/") ||
                                ctok_is(&e->t[j], "?") || ctok_is(&e->t[j], ",")))
                        break;
                    j++;
                }
                if (e->env->sizeof_expr(e->env->ctx, &e->t[e->i], j - e->i, &out)) {
                    e->v = (int64_t)out;
                    e->uns = true;
                    e->i = j;
                    return true;
                }
            }
            stop(e, CICE_NOT_CONST);
            return false;
        }
        /* An identifier is a constant only when it is an enumerator. */
        if (e->env && e->env->enumerator &&
            e->env->enumerator(e->env->ctx, t->p, t->n, &v, &uns)) {
            if (is(e, "(")) {
                stop(e, CICE_NOT_CONST);      /* a call is not an ICE */
                return false;
            }
            e->v = v;
            e->uns = uns;
            e->i++;
            return true;
        }
        if (is(e, "("))
            stop(e, CICE_NOT_CONST);
        else
            stop(e, CICE_NOT_CONST);          /* `_FOO` left unexpanded */
        return false;
    }
    case CTK_STRING:
        /* A string literal is an address, not an integer.  It is useful only
           under sizeof, which the environment answers above. */
        stop(e, CICE_NOT_CONST);
        return false;
    default:
        break;
    }
    stop(e, CICE_NOT_CONST);
    return false;
}

static bool unary(Ice *e, int depth);

static bool cast_or_paren(Ice *e, int depth) {
    uint32_t after = 0;

    if (is(e, "(") && cast_ahead(e, &after)) {
        uint32_t inner = e->i + 1, n = after - 1 - inner;
        uint32_t size = 0, align = 0;
        bool ok, saved;

        e->i = after;
        if (depth > ICE_MAX_DEPTH) {
            stop(e, CICE_UNSUPPORTED);
            return false;
        }
        saved = e->cast_operand;
        e->cast_operand = true;
        ok = unary(e, depth + 1);
        e->cast_operand = saved;
        if (!ok)
            return false;
        /* C99 6.6p6: a cast in an integer constant expression may only convert
           to an integer type; a pointer cast such as `(void *)0` (NULL) is a
           pointer constant, not an integer constant expression. */
        for (uint32_t k = 0; k < n; k++) {
            if (ctok_is(&e->t[inner + k], "*") || ctok_is(&e->t[inner + k], "[")) {
                stop(e, CICE_UNSUPPORTED);
                return false;
            }
        }
        if (!e->env || !e->env->type_layout ||
            !e->env->type_layout(e->env->ctx, &e->t[inner], n, &size, &align)) {
            stop(e, CICE_UNSUPPORTED);        /* a width this reader cannot apply */
            return false;
        }
        if (size == 0 || size >= 8) {
            e->uns = true;                    /* a pointer-sized or wider type */
            return true;
        }
        {
            uint32_t bits = size * 8;
            uint64_t v = (uint64_t)e->v;
            uint64_t mask = bits >= 64 ? ~(uint64_t)0 : (((uint64_t)1 << bits) - 1);
            bool sgn = !type_unsigned(&e->t[inner], n);

            v &= mask;
            /* C99 6.3.1.3: the value is converted to the target type.  A
               narrowing signed type keeps the value's sign, so the bit
               pattern is sign-extended when its sign bit is set; an
               unsigned type zero-extends.  The type-name's own spelling is
               what tells the two apart (the layout callback has no
               signedness). */
            if (sgn && (v & ((uint64_t)1 << (bits - 1))))
                v |= ~mask;
            e->v = (int64_t)v;
            e->uns = !sgn;
        }
        return true;
    }
    return unary(e, depth);
}

static bool unary(Ice *e, int depth) {
    if (depth > ICE_MAX_DEPTH) {
        stop(e, CICE_UNSUPPORTED);
        return false;
    }
    if (take(e, "+"))
        return cast_or_paren(e, depth + 1);
    if (take(e, "-")) {
        if (!cast_or_paren(e, depth + 1))
            return false;
        e->v = (int64_t)(-(uint64_t)e->v);
        return true;
    }
    if (take(e, "~")) {
        if (!cast_or_paren(e, depth + 1))
            return false;
        e->v = ~e->v;
        return true;
    }
    if (take(e, "!")) {
        if (!cast_or_paren(e, depth + 1))
            return false;
        e->v = e->v == 0;
        e->uns = false;
        return true;
    }
    if (is(e, "(")) {
        uint32_t after;

        if (cast_ahead(e, &after))
            return cast_or_paren(e, depth);
        /* A parenthesised expression, not a cast: `(1 + 2)`.  Advancing
           past `(` before recursing is what keeps the evaluator from
           re-entering unary() at the same token forever (the header's
           promise that it never loops). */
        e->i++;
        if (!cond(e, depth + 1))
            return false;
        if (!take(e, ")")) {
            stop(e, CICE_NOT_CONST);
            return false;
        }
        return true;
    }
    return primary(e, depth);
}

typedef struct Level { const char *op; int code; } Level;

/* Binary levels, loosest first.  `||` and `&&` keep C's short-circuit result
   (0 or 1), and do not evaluate the operand the result does not depend on
   (C99 6.6p3/p4). */
static const Level levels[] = {
    { "||", 'O' }, { "&&", 'A' }, { "|", '|' }, { "^", '^' }, { "&", '&' },
    { "==", 'E' }, { "!=", 'N' },
    { "<", '<' }, { ">", '>' }, { "<=", 'L' }, { ">=", 'G' },
    { "<<", 'l' }, { ">>", 'r' },
    { "+", '+' }, { "-", '-' },
    { "*", '*' }, { "/", '/' }, { "%", '%' },
    { NULL, 0 }
};

/* The binary level of a punctuator token, or -1 when it is not a binary
   operator this evaluator models. */
static int op_level(const CTok *t) {
    for (int k = 0; levels[k].op; k++)
        if (ctok_is(t, levels[k].op))
            return k;
    return -1;
}

/* Skip one unevaluated operand of the binary operator at `level`.  C99
   6.6p3 allows the unevaluated subexpression of `&&`/`||` to contain
   anything, including the `1/0` of 6.6p4, so the tokens are not evaluated
   at all.  The scan ends where the operand ends: a closing bracket at depth
   0, a comma, `?`/`:` (looser than every binary operator), or an operator
   at `level` or looser in binary (not unary) position.  It always consumes
   a token or stops, so it cannot loop. */
static void skip_operand(Ice *e, int level) {
    uint32_t depth = 0;
    bool seen = false;             /* an operand has been seen at this level */

    while (e->i < e->n) {
        const CTok *t = &e->t[e->i];

        if (ctok_is(t, "(") || ctok_is(t, "[")) {
            depth++;
            e->i++;
            seen = false;
            continue;
        }
        if (ctok_is(t, ")") || ctok_is(t, "]")) {
            if (depth == 0)
                break;
            depth--;
            e->i++;
            seen = true;
            continue;
        }
        if (depth > 0) {
            e->i++;
            continue;
        }
        if (ctok_is(t, ",") || ctok_is(t, "?") || ctok_is(t, ":"))
            break;
        {
            int lv = op_level(t);

            if (lv >= 0) {
                if (seen && lv <= level)
                    break;
                e->i++;
                seen = false;
                continue;
            }
        }
        e->i++;
        seen = true;
    }
}

/* Skip one conditional-expression, for the untaken branch of `?:`.  Stops at
   the `:` that belongs to the enclosing conditional, a comma, a closing
   bracket at depth 0, or the end of the tokens. */
static void skip_conditional(Ice *e) {
    uint32_t depth = 0, qdepth = 0;

    while (e->i < e->n) {
        const CTok *t = &e->t[e->i];

        if (ctok_is(t, "(") || ctok_is(t, "[")) {
            depth++;
            e->i++;
            continue;
        }
        if (ctok_is(t, ")") || ctok_is(t, "]")) {
            if (depth == 0)
                break;
            depth--;
            e->i++;
            continue;
        }
        if (depth > 0) {
            e->i++;
            continue;
        }
        if (ctok_is(t, ","))
            break;
        if (ctok_is(t, "?")) {
            qdepth++;
            e->i++;
            continue;
        }
        if (ctok_is(t, ":")) {
            if (qdepth == 0)
                break;
            qdepth--;
            e->i++;
            continue;
        }
        e->i++;
    }
}

static bool binary(Ice *e, int level, int depth) {
    int64_t a;
    bool ua;

    if (!levels[level].op)
        return cast_or_paren(e, depth);
    if (!binary(e, level + 1, depth))
        return false;
    for (;;) {
        const Level *lv = &levels[level];
        int64_t b, r;
        bool ub, ur;

        if (!is(e, lv->op))
            return true;
        e->i++;
        a = e->v;
        ua = e->uns;
        if (lv->code == 'O' || lv->code == 'A') {
            bool shorted = lv->code == 'O' ? a != 0 : a == 0;

            if (shorted) {
                skip_operand(e, level);
                e->v = lv->code == 'O' ? 1 : 0;
            } else {
                if (!binary(e, level + 1, depth))
                    return false;
                e->v = e->v != 0;
            }
            e->uns = false;
            continue;
        }
        if (!binary(e, level + 1, depth))
            return false;
        b = e->v;
        ub = e->uns;
        if (lv->code == 'l' || lv->code == 'r') {
            if (!arith(e, lv->code, a, ua, b, ub, &r, &ur))
                return false;
        } else if (!arith(e, lv->code, a, ua, b, ub, &r, &ur)) {
            return false;
        }
        e->v = r;
        e->uns = ur;
    }
}

static bool cond(Ice *e, int depth) {
    int64_t c;
    bool uc;

    if (!binary(e, 0, depth))
        return false;
    if (!take(e, "?"))
        return true;
    c = e->v;
    uc = e->uns;
    (void)uc;
    if (c == 0) {
        /* The then-branch is not evaluated (C99 6.6p3): skip its tokens and
           evaluate the else-branch. */
        skip_conditional(e);
        if (!take(e, ":")) {
            stop(e, CICE_NOT_CONST);
            return false;
        }
        return cond(e, depth + 1);
    }
    if (!cond(e, depth + 1))
        return false;
    if (!take(e, ":")) {
        stop(e, CICE_NOT_CONST);
        return false;
    }
    skip_conditional(e);
    return true;
}

CICEStatus cice_eval(const CTok *t, uint32_t n, const CICEEnv *env,
                     int64_t *out, bool *uns) {
    Ice e;

    memset(&e, 0, sizeof e);
    e.t = t;
    e.n = n;
    e.env = env;
    e.st = CICE_OK;
    if (n == 0)
        return CICE_NOT_CONST;
    if (!cond(&e, 0))
        return e.st == CICE_OK ? CICE_NOT_CONST : e.st;
    if (e.i < e.n) {
        /* Trailing tokens: `a, b`, `a b`, `a = 1`.  None of them is an
           integer constant expression, but `&a` and a designated initialiser
           also land here and are not the caller's business. */
        return CICE_NOT_CONST;
    }
    if (out)
        *out = e.v;
    if (uns)
        *uns = e.uns;
    return CICE_OK;
}
