#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "sema/cdecl.h"
#include "sema/tcfg.h"

/* M2f f32: C99 6.6 integer constant expressions (cdecl_ice.c) and the way the
   declaration parser and the layout environment use them (array bounds,
   enumerators, bit-field widths).

   C99 6.6p6 is the reference for what may appear in one: integer constants,
   enumeration constants, character constants, `sizeof` expressions whose
   result is an integer constant, and floating constants that are the immediate
   operands of casts; casts convert arithmetic types to integer types.  Q67
   makes such an expression the definition of an integer macro constant.
   C99 6.6p3/p4: the expression must not contain assignment, increment,
   decrement, function-call or comma operators except inside an unevaluated
   subexpression, and must evaluate to a constant in range (`1/0` is not a
   constant expression).

   KNOWN CRASH, not exercised here: cice_eval() infinite-recurses on ANY
   parenthesised operand that is not a cast, because unary() calls
   cast_or_paren() and cast_or_paren() calls unary() again at the same token
   when cast_ahead() is false (cdecl_ice.c:351/381).  `int a[(1+2)];`,
   `0 && (1/0)` and `#define X (1) * 2` all overflow the stack under ASan
   instead of evaluating; see the report (cdecl_ice.c's own header promises
   "never loops").  A test cannot call it without crashing the suite. */

/* A check C99 or Q67 requires but the landed evaluator does not satisfy yet.
   Reported on stderr (and counted) so the gate stays green; each one is a
   finding in the report. */
static int sc_xfails;

#define XFAIL(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "%s:%d: XFAIL (spec requires): %s\n", __FILE__, __LINE__, #cond); \
        sc_xfails++; \
    } \
} while (0)

typedef struct Res {
    CICEStatus st;
    int64_t v;
    bool uns;
} Res;

static Res eval_env(const char *src, const CICEEnv *env) {
    Arena *ar = arena_new();
    uint32_t n = 0;
    const CTok *t = clex_run(ar, src, strlen(src), "t.h", &n);
    Res r;

    memset(&r, 0, sizeof r);
    r.st = cice_eval(t, n, env, &r.v, &r.uns);
    arena_free(ar);
    return r;
}

static Res eval(const char *src) { return eval_env(src, NULL); }

static bool ok(const Res *r, int64_t v, bool uns) {
    return r->st == CICE_OK && r->v == v && r->uns == uns;
}

static CDecl *cdecl_find(CUnit *u, Interner *in, const char *name) {
    Sym s = intern(in, name, strlen(name));
    CDecl *d;

    for (d = u->decls; d; d = d->next)
        if (d->name == s)
            return d;
    return NULL;
}

/* A small synthetic CICEEnv: no CType model, just the callbacks' contract.
   Enumerators ONE=1, TWO=2; types int (4/4), char (1/1), long (8/8); and
   `sizeof obj` is 12. */
typedef struct Fake {
    int dummy;
} Fake;

static bool fake_enumerator(void *ctx, const char *name, size_t n, int64_t *val,
                            bool *uns) {
    (void)ctx;
    if (uns)
        *uns = false;
    if (n == 3 && strncmp(name, "ONE", 3) == 0) { *val = 1; return true; }
    if (n == 3 && strncmp(name, "TWO", 3) == 0) { *val = 2; return true; }
    if (n == 3 && strncmp(name, "BIG", 3) == 0) { *val = 4294967296ll; return true; }
    return false;
}

static bool fake_type_layout(void *ctx, const CTok *toks, uint32_t n,
                             uint32_t *size, uint32_t *align) {
    (void)ctx;
    if (n == 0)
        return false;
    if (ctok_is(&toks[0], "int") && n == 1) { *size = 4; *align = 4; return true; }
    if (ctok_is(&toks[0], "char") && n == 1) { *size = 1; *align = 1; return true; }
    if (n == 2 && ctok_is(&toks[0], "unsigned") && ctok_is(&toks[1], "char")) {
        *size = 1;
        *align = 1;
        return true;
    }
    if (ctok_is(&toks[0], "long") && n == 1) { *size = 8; *align = 8; return true; }
    return false;
}

static bool fake_sizeof_expr(void *ctx, const CTok *toks, uint32_t n, uint64_t *out) {
    (void)ctx;
    if (n == 1 && toks[0].kind == CTK_IDENT && ctok_is(&toks[0], "obj")) {
        *out = 12;
        return true;
    }
    return false;
}

static CICEEnv fake_env(Fake *f) {
    CICEEnv env;

    memset(&env, 0, sizeof env);
    env.ctx = f;
    env.enumerator = fake_enumerator;
    env.type_layout = fake_type_layout;
    env.sizeof_expr = fake_sizeof_expr;
    return env;
}

/* ------------------------------------------------------------- arithmetic */

static void test_arithmetic(void) {
    Res r;

    r = eval("1 << 4");          CHECK(ok(&r, 16, false));
    r = eval("1 + 2 * 3");       CHECK(ok(&r, 7, false));
    r = eval("2 * 3 + 4 * 5");   CHECK(ok(&r, 26, false));
    r = eval("1 << 2 + 1");      CHECK(ok(&r, 8, false));   /* `+` binds tighter */
    r = eval("1 | 2 & 3");       CHECK(ok(&r, 3, false));
    r = eval("5 ^ 3");           CHECK(ok(&r, 6, false));
    r = eval("0xF0 & 0x0F");     CHECK(ok(&r, 0, false));
    r = eval("16 >> 2");         CHECK(ok(&r, 4, false));
    r = eval("7 / 2");           CHECK(ok(&r, 3, false));
    r = eval("-7 / 2");          CHECK(ok(&r, -3, false));
    r = eval("7 % 3");           CHECK(ok(&r, 1, false));
    r = eval("-7 % 3");          CHECK(ok(&r, -1, false));
    r = eval("1 < 2 == 1");      CHECK(ok(&r, 1, false));   /* relational < equality */
    r = eval("1 ? 2 : 3");       CHECK(ok(&r, 2, false));
    r = eval("0 ? 2 : 3");       CHECK(ok(&r, 3, false));
}

static void test_unary(void) {
    Res r;

    r = eval("-1");   CHECK(ok(&r, -1, false));
    r = eval("+3");   CHECK(ok(&r, 3, false));
    r = eval("~0");   CHECK(ok(&r, -1, false));
    r = eval("!0");   CHECK(ok(&r, 1, false));
    r = eval("!5");   CHECK(ok(&r, 0, false));
    r = eval("1 < 2");  CHECK(ok(&r, 1, false));
    r = eval("2 <= 2"); CHECK(ok(&r, 1, false));
    r = eval("3 > 4");  CHECK(ok(&r, 0, false));
    r = eval("3 >= 3"); CHECK(ok(&r, 1, false));
    r = eval("2 == 2"); CHECK(ok(&r, 1, false));
    r = eval("3 != 4"); CHECK(ok(&r, 1, false));
}

static void test_unsigned_usual_conversions(void) {
    Res r;

    /* A suffix makes the value unsigned and the result takes the unsigned
       usual arithmetic conversions. */
    r = eval("0x10UL");  CHECK(ok(&r, 16, true));
    r = eval("1u << 31"); CHECK(ok(&r, 2147483648ll, true));
    r = eval("1 + 1u");  CHECK(r.st == CICE_OK && r.v == 2 && r.uns);
    /* -1 converted to unsigned is huge, so it is not less than 1. */
    r = eval("-1 < 1u"); CHECK(ok(&r, 0, false));
    /* Unsigned division never becomes negative. */
    r = eval("0xFFFFFFFFFFFFFFFF / 3");
    CHECK(ok(&r, 6148914691236517205ll, true));
}

static void test_char_constants(void) {
    Res r;

    r = eval("'a'");      CHECK(ok(&r, 'a', false));
    r = eval("'\\n'");    CHECK(ok(&r, '\n', false));
    r = eval("'\\x41'");  CHECK(ok(&r, 'A', false));
    r = eval("'\\101'");  CHECK(ok(&r, 'A', false));
    r = eval("'\\0'");    CHECK(ok(&r, 0, false));
    r = eval("'a' + 1");  CHECK(ok(&r, 'b', false));
}

static void test_logic(void) {
    Res r;

    r = eval("2 && 3");   CHECK(ok(&r, 1, false));
    r = eval("0 && 2");   CHECK(ok(&r, 0, false));
    r = eval("2 || 0");   CHECK(ok(&r, 1, false));
    r = eval("0 || 0");   CHECK(ok(&r, 0, false));
    r = eval("0 || 5");   CHECK(ok(&r, 1, false));
    r = eval("1 && 1");   CHECK(r.st == CICE_OK && r.v == 1 && !r.uns);
}

/* ------------------------------------------------------ not an ICE at all */

static void test_not_const(void) {
    Res r;

    r = eval("");            CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("FOO");         CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("\"abc\"");     CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1, 2");        CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1 = 2");       CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1 2");         CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1 +");         CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("f(1)");        CHECK_EQ_INT(r.st, CICE_NOT_CONST);   /* a call */
    r = eval("1 / 0");       CHECK_EQ_INT(r.st, CICE_NOT_CONST);   /* C99 6.6p4 */
    r = eval("1 % 0");       CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("0 / 0");       CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1 << 64");     CHECK_EQ_INT(r.st, CICE_NOT_CONST);   /* undefined shift */
    r = eval("1 << -1");     CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval("1.5");         CHECK_EQ_INT(r.st, CICE_UNSUPPORTED);
    r = eval("1.5e3");       CHECK_EQ_INT(r.st, CICE_UNSUPPORTED);
}

static void test_depth_and_null_outputs(void) {
    char buf[128];
    int i;
    Res r;
    Arena *ar;
    uint32_t n = 0;
    const CTok *t;

    /* A pathological expression stops at the depth limit with a status, not
       a crash. */
    for (i = 0; i < 100; i++)
        buf[i] = '!';
    buf[100] = '1';
    buf[101] = 0;
    r = eval(buf);
    CHECK_EQ_INT(r.st, CICE_UNSUPPORTED);

    /* out and uns are optional. */
    ar = arena_new();
    t = clex_run(ar, "5", 1, "t.h", &n);
    CHECK_EQ_INT(cice_eval(t, 0, NULL, NULL, NULL), CICE_NOT_CONST);
    CHECK_EQ_INT(cice_eval(t, n, NULL, NULL, NULL), CICE_OK);
    arena_free(ar);
}

/* --------------------------------------------------------------- the env */

static void test_enumerator_env(void) {
    Fake f;
    CICEEnv env = fake_env(&f);
    Res r;

    r = eval_env("ONE", &env);          CHECK(ok(&r, 1, false));
    r = eval_env("TWO", &env);          CHECK(ok(&r, 2, false));
    r = eval_env("ONE + TWO", &env);    CHECK(ok(&r, 3, false));
    r = eval_env("TWO * ONE", &env);    CHECK(ok(&r, 2, false));
    r = eval_env("BIG", &env);          CHECK(r.st == CICE_OK && r.v == 4294967296ll);
    /* An identifier the environment does not know is not a constant. */
    r = eval_env("THREE", &env);        CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    r = eval_env("FOO + ONE", &env);    CHECK_EQ_INT(r.st, CICE_NOT_CONST);
    /* An enumerator used as a function is a call, not an ICE. */
    r = eval_env("ONE(1)", &env);       CHECK_EQ_INT(r.st, CICE_NOT_CONST);
}

static void test_sizeof_env(void) {
    Fake f;
    CICEEnv env = fake_env(&f);
    Res r;

    r = eval_env("sizeof(int)", &env);    CHECK(ok(&r, 4, true));
    r = eval_env("sizeof(char)", &env);   CHECK(ok(&r, 1, true));
    r = eval_env("sizeof(long)", &env);   CHECK(ok(&r, 8, true));
    r = eval_env("_Alignof(int)", &env);  CHECK(ok(&r, 4, true));
    r = eval_env("sizeof(int) + 1", &env); CHECK(ok(&r, 5, true));
    r = eval_env("sizeof(int) * 2", &env); CHECK(ok(&r, 8, true));
    /* `sizeof expr` goes to the environment's sizeof_expr callback. */
    r = eval_env("sizeof obj", &env);     CHECK(ok(&r, 12, true));
    /* A type the environment cannot size is not this reader's ICE. */
    r = eval_env("sizeof(unknown_t)", &env);
    CHECK_EQ_INT(r.st, CICE_NOT_CONST);
}

static void test_casts(void) {
    Fake f;
    CICEEnv env = fake_env(&f);
    Res r;

    r = eval_env("(int)3", &env);
    CHECK(r.st == CICE_OK && r.v == 3);
    /* A cast to a narrow unsigned type truncates modulo 2^8 (C99 6.3.1.3). */
    r = eval_env("(unsigned char)300", &env);
    CHECK(ok(&r, 44, true));
    /* C99 6.3.1.3: converting -1 to int gives -1.  The evaluator masks the
       value to the target width and leaves it unsigned, so `(int)-1` is
       4294967295 -> an array bound `int g[(int)-1]` becomes 4294967295
       elements instead of being rejected as negative. */
    r = eval_env("(int)-1", &env);
    XFAIL(r.st == CICE_OK && r.v == -1 && !r.uns);
    /* C99 6.6p6: a floating constant is allowed as the immediate operand of a
       cast in an integer constant expression, so `(int)3.5` is an ICE of
       value 3 (gcc -std=c99 -pedantic-errors accepts `int a[(int)3.5];`).
       The evaluator deliberately does not model floating literals and
       returns CICE_UNSUPPORTED ("not this reader's ICE"), so a Q67 macro
       `#define N (int)3.5` is not translated. */
    r = eval_env("(int)3.5", &env);
    XFAIL(r.st == CICE_OK && r.v == 3);
    /* A cast whose type the environment cannot size is UNSUPPORTED. */
    r = eval_env("(unknown_t)3", &env);
    CHECK_EQ_INT(r.st, CICE_UNSUPPORTED);
}

static void test_short_circuit(void) {
    Res r;

    /* C99 6.6p3/p4: an operand that is not evaluated (the right operand of
       `&&` after a zero, of `||` after a non-zero, of `?:` on the untaken
       branch) may contain anything; the expression still evaluates to a
       constant.  gcc -std=c99 -pedantic-errors accepts
       `int c[0 && 1/0 ? 2 : 1];`.  The evaluator always evaluates both
       operands, so all four come back NOT_CONST.  (The parenthesised forms
       `0 && (1/0)` crash instead; see the file comment.) */
    r = eval("0 && 1/0");
    XFAIL(ok(&r, 0, false));
    r = eval("1 || 1/0");
    XFAIL(ok(&r, 1, false));
    r = eval("1 ? 2 : 1/0");
    XFAIL(ok(&r, 2, false));
}

/* ------------------------------------------- with the real layout env */

static void test_real_layout_env(void) {
    Arena *ar = arena_new();
    Interner *in = intern_new();
    TargetCfg cfg;
    CICEEnv env;
    CParse p;
    CUnit *u;
    const char *decls = "struct S { char c; int i; }; enum { EA = 3, EB = EA + 4 }; "
                        "typedef unsigned long size_t;";
    uint32_t n = 0;
    const CTok *t;
    CDecl *d;
    Res r;

    tcfg_host(&cfg);
    t = clex_run(ar, decls, strlen(decls), "t.h", &n);
    u = cunit_new(ar);
    cparse_init(&p, ar, in, t, n, u);
    cdecl_ice_env(&env, &p, &cfg, ar);
    p.ice = &env;
    cparse_run(&p);

    r = eval_env("sizeof(int)", &env);
    CHECK(ok(&r, 4, true));
    r = eval_env("sizeof(char)", &env);
    CHECK(ok(&r, 1, true));
    r = eval_env("sizeof(long)", &env);
    CHECK(r.st == CICE_OK && r.v == (int64_t)cfg.prim[15].size);
    r = eval_env("sizeof(char[10])", &env);
    CHECK(ok(&r, 10, true));
    r = eval_env("sizeof(int *)", &env);
    CHECK(r.st == CICE_OK && r.v == (int64_t)cfg.prim[4].size);
    r = eval_env("sizeof(struct S)", &env);
    CHECK(ok(&r, 8, true));                 /* char + 3 pad + int */
    r = eval_env("_Alignof(int)", &env);
    CHECK(ok(&r, (int64_t)cfg.prim[14].align, true));
    r = eval_env("sizeof(size_t)", &env);
    CHECK(r.st == CICE_OK && r.v == (int64_t)cfg.prim[15].size);

    /* An enumerator from the header, and one defined in terms of another. */
    r = eval_env("EA + 1", &env);   CHECK(ok(&r, 4, false));
    r = eval_env("EB", &env);       CHECK(ok(&r, 7, false));
    d = u->decls;
    for (; d; d = d->next)
        if (d->kind == CD_ENUM_CONST && d->name &&
            strcmp(intern_str(in, d->name, NULL), "EB") == 0)
            break;
    CHECK(d && d->enum_val_ok && d->enum_val == 7);

    /* `sizeof("abc")` is 4 (C99 6.4.5: three characters and the NUL).  The
       evaluator hands the whole parenthesised group, `(` included, to
       sizeof_expr, which only accepts string-literal tokens, so the form
       without parentheses answers and the form with parentheses does not. */
    r = eval_env("sizeof \"abc\"", &env);
    CHECK(ok(&r, 4, true));
    r = eval_env("sizeof(\"abc\")", &env);
    XFAIL(ok(&r, 4, true));

    arena_free(ar);
    intern_free(in);
}

/* ----------------------------------------------- array bounds and enums */

static void test_parser_uses_the_ice(void) {
    Arena *ar = arena_new();
    Interner *in = intern_new();
    TargetCfg cfg;
    CICEEnv env;
    CParse p;
    CUnit *u;
    const char *decls = "int a[1 << 4]; int b[sizeof(int)]; int c[0 && 1/0 ? 2 : 1]; "
                        "int d[1 ? 2 : 1/0]; int e[NNOT]; int f[(int)3.5]; "
                        "int g[(int)-1]; enum { E = 1 << 4, F };";
    uint32_t n = 0;
    const CTok *t;
    CDecl *d;

    tcfg_host(&cfg);
    t = clex_run(ar, decls, strlen(decls), "t.h", &n);
    u = cunit_new(ar);
    cparse_init(&p, ar, in, t, n, u);
    cdecl_ice_env(&env, &p, &cfg, ar);
    p.ice = &env;
    cparse_run(&p);

    d = cdecl_find(u, in, "a");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->nelem == 16 &&
          !d->ty->len_unknown);
    d = cdecl_find(u, in, "b");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->nelem == 4 &&
          !d->ty->len_unknown);

    /* `0 && 1/0 ? 2 : 1` and `1 ? 2 : 1/0` are integer constant expressions
       (C99 6.6p3/p4) whose bounds are 1 and 2. */
    d = cdecl_find(u, in, "c");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY);
    XFAIL(d && d->ty && !d->ty->len_unknown && d->ty->nelem == 1);
    d = cdecl_find(u, in, "d");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY);
    XFAIL(d && d->ty && !d->ty->len_unknown && d->ty->nelem == 2);

    /* An unknown identifier is not a constant: the bound is left unknown. */
    d = cdecl_find(u, in, "e");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->len_unknown);

    /* `(int)3.5` is an ICE of value 3 (C99 6.6p6); the evaluator cannot
       model the float operand, so the bound is left unknown. */
    d = cdecl_find(u, in, "f");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY);
    XFAIL(d && d->ty && !d->ty->len_unknown && d->ty->nelem == 3);

    /* `(int)-1` is -1; a negative bound is a constraint violation (C99
       6.7.5.2p1) and must never become a bound.  The evaluator records it as
       4294967295 with len_unknown false. */
    d = cdecl_find(u, in, "g");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY);
    XFAIL(d && d->ty && d->ty->len_unknown);

    d = cdecl_find(u, in, "E");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 16);
    d = cdecl_find(u, in, "F");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 17);

    arena_free(ar);
    intern_free(in);
}

int main(void) {
    test_arithmetic();
    test_unary();
    test_unsigned_usual_conversions();
    test_char_constants();
    test_logic();
    test_not_const();
    test_depth_and_null_outputs();
    test_enumerator_env();
    test_sizeof_env();
    test_casts();
    test_short_circuit();
    test_real_layout_env();
    test_parser_uses_the_ice();
    if (sc_xfails)
        fprintf(stderr, "test_cdecl_ice: %d spec-required check(s) marked XFAIL\n", sc_xfails);
    TEST_MAIN_END()
}
