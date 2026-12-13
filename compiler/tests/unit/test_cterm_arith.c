#include "harness.h"

#include <stdint.h>
#include <string.h>

#include "base/codes.h"
#include "sema/tyintern.h"
#include "sema/types.h"

/* M3a A28: const-term arithmetic (Q205).  `+ - *` build a canonical
   polynomial normal form over CONST_PARAM, `/ %` an opaque neutral node;
   equal normal forms are the same interned ConstTerm. */

typedef struct Ctx { TyCtx *tc; Interner *in; } Ctx;

static Sym param_name(void *self, const void *decl, uint32_t idx) {
    static const char *const names[] = { "N", "R" };
    Interner *in = self;

    (void)decl;
    if (idx >= sizeof names / sizeof names[0])
        return 0;
    return intern(in, names[idx], strlen(names[idx]));
}

static int64_t val_i64(const ConstTerm *t) {
    int64_t x;

    memcpy(&x, &t->val, sizeof x);
    return x;
}

static const ConstTerm *add(Ctx *x, const ConstTerm *a, const ConstTerm *b, unsigned *err) {
    return cterm_arith(x->tc, CTO_ADD, a, b, err);
}

static const ConstTerm *sub(Ctx *x, const ConstTerm *a, const ConstTerm *b, unsigned *err) {
    return cterm_arith(x->tc, CTO_SUB, a, b, err);
}

static const ConstTerm *mul(Ctx *x, const ConstTerm *a, const ConstTerm *b, unsigned *err) {
    return cterm_arith(x->tc, CTO_MUL, a, b, err);
}

static const ConstTerm *divide(Ctx *x, const ConstTerm *a, const ConstTerm *b, unsigned *err) {
    return cterm_arith(x->tc, CTO_DIV, a, b, err);
}

static const ConstTerm *rem(Ctx *x, const ConstTerm *a, const ConstTerm *b, unsigned *err) {
    return cterm_arith(x->tc, CTO_REM, a, b, err);
}

static const char *nf(TyCtx *tc, const ConstTerm *t) {
    return cterm_neutral_str(tc, t);
}

static void test_commutativity(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &x, 0);
    const ConstTerm *one = cterm_val(tc, 1);
    const ConstTerm *l, *r;
    unsigned err = 77;

    l = add(x, n, one, &err);
    CHECK_EQ_INT(err, 0);
    r = add(x, one, n, &err);
    CHECK_EQ_INT(err, 0);
    CHECK(l != NULL && r != NULL);
    CHECK(l == r);                                    /* N+1 == 1+N, interned */
    CHECK_EQ_INT(l->k, CONST_NEUTRAL);
    CHECK_EQ_STR(nf(tc, l), "N+1");
    CHECK_EQ_STR(nf(tc, r), "N+1");
}

static void test_cancel(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &x, 0);
    const ConstTerm *two = cterm_val(tc, 2);
    const ConstTerm *m, *d;
    unsigned err;

    m = mul(x, two, n, &err);
    CHECK_EQ_INT(err, 0);
    d = sub(x, m, n, &err);
    CHECK_EQ_INT(err, 0);
    CHECK(d == n);                                    /* 2*N - N == N */
    CHECK_EQ_INT(d->k, CONST_PARAM);
    CHECK(nf(tc, d) == NULL);                         /* non-neutral: no normal form */
}


static void test_distribute(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &x, 0);
    const ConstTerm *one = cterm_val(tc, 1);
    const ConstTerm *two = cterm_val(tc, 2);
    const ConstTerm *lhs, *rhs, *l2, *r2;
    unsigned err;

    lhs = add(x, n, one, &err);
    lhs = mul(x, lhs, two, &err);
    CHECK_EQ_INT(err, 0);

    l2 = mul(x, two, n, &err);
    r2 = add(x, l2, two, &err);
    CHECK_EQ_INT(err, 0);
    rhs = r2;

    CHECK(lhs == rhs);                                /* (N+1)*2 == 2*N+2 */
    CHECK_EQ_STR(nf(tc, lhs), "2*N+2");
    CHECK_EQ_STR(nf(tc, rhs), "2*N+2");
}

static void test_neutral(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &x, 0);
    const ConstTerm *two = cterm_val(tc, 2);
    const ConstTerm *h1, *h2, *flip;
    unsigned err;

    h1 = divide(x, n, two, &err);
    CHECK_EQ_INT(err, 0);
    h2 = divide(x, n, two, &err);
    CHECK_EQ_INT(err, 0);
    flip = divide(x, two, n, &err);
    CHECK_EQ_INT(err, 0);

    CHECK(h1 != NULL && flip != NULL);
    CHECK(h1 == h2);                                  /* repeated N/2 is the same node */
    CHECK(h1->k == CONST_NEUTRAL);
    CHECK_EQ_STR(nf(tc, h1), "N/2");
    CHECK_EQ_STR(nf(tc, flip), "2/N");
    CHECK(h1 != n);                                   /* N/2 is not the parameter N */
    CHECK(h1 != flip);                                /* nor a different opaque node */
    CHECK(h1 != mul(x, n, two, &err));                /* nor the polynomial N*2 */
}

static void test_fold(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *r;
    unsigned err = 99;

    r = add(x, cterm_val(tc, 3), cterm_val(tc, 4), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && r->k == CONST_VAL && val_i64(r) == 7);
    CHECK(nf(tc, r) == NULL);

    r = sub(x, cterm_val(tc, 3), cterm_val(tc, 4), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && r->k == CONST_VAL && val_i64(r) == -1);

    r = mul(x, cterm_val(tc, 6), cterm_val(tc, 7), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && val_i64(r) == 42);

    r = divide(x, cterm_val(tc, 12), cterm_val(tc, 4), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && val_i64(r) == 3);

    r = rem(x, cterm_val(tc, 7), cterm_val(tc, 4), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && val_i64(r) == 3);

    /* folding an already-interned polynomial back to a value */
    r = sub(x, cterm_val(tc, 2), cterm_val(tc, 2), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(r && r->k == CONST_VAL && val_i64(r) == 0);
}

static void test_errors(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *max = cterm_val(tc, (uint64_t)INT64_MAX);
    const ConstTerm *min = cterm_val(tc, (uint64_t)INT64_MIN);
    const ConstTerm *one = cterm_val(tc, 1);
    const ConstTerm *two = cterm_val(tc, 2);
    const ConstTerm *r;
    unsigned err;

    err = 0;
    r = add(x, max, one, &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = sub(x, min, one, &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = sub(x, cterm_val(tc, 0), min, &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = mul(x, max, two, &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = divide(x, one, cterm_val(tc, 0), &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = rem(x, one, cterm_val(tc, 0), &err);
    CHECK(r == NULL && err == E_300);

    err = 0;
    r = divide(x, min, cterm_val(tc, (uint64_t)-1), &err);
    CHECK(r == NULL && err == E_300);

    /* a missing operand is E300 too */
    err = 0;
    r = cterm_arith(tc, CTO_ADD, NULL, one, &err);
    CHECK(r == NULL && err == E_300);
}

static void test_render_param(Ctx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *r = cterm_param(tc, &x, 1);      /* R */
    const ConstTerm *d;
    unsigned err;

    d = sub(x, r, cterm_val(tc, 1), &err);
    CHECK_EQ_INT(err, 0);
    CHECK(d && d->k == CONST_NEUTRAL);
    CHECK_EQ_STR(nf(tc, d), "R-1");

    /* non-neutral terms have no written normal form; an unregistered
       neutral hash renders nothing */
    CHECK(nf(tc, r) == NULL);
    CHECK(nf(tc, cterm_val(tc, 5)) == NULL);
    CHECK(nf(tc, cterm_neutral(tc, 0xdeadbeefu)) == NULL);
}

/* A process may hold more than one compilation: each TyCtx keeps its own
   nf_hash -> normal-form registry.  It used to be a fixed eight rows and the
   ninth registration replaced row 0, so a context that had already interned
   neutrals could no longer render them.  This runs first so the first row
   registered belongs to a TyCtx created here. */
static void test_registry_growth(Arena *a, Interner *in) {
    enum { NT = 12 };
    TyCtx *tc[NT];
    TyHost host[NT];
    const ConstTerm *t[NT];
    size_t i;

    for (i = 0; i < NT; i++) {
        unsigned err = 0;

        tc[i] = tyctx_new(a, in);
        host[i] = (TyHost){ .self = in, .param_name = param_name };
        tyctx_set_host(tc[i], &host[i]);
        t[i] = cterm_arith(tc[i], CTO_ADD, cterm_param(tc[i], &tc[i], 0),
                           cterm_val(tc[i], 1), &err);
        CHECK_EQ_INT(err, 0);
        CHECK(t[i] != NULL && t[i]->k == CONST_NEUTRAL);
    }
    for (i = 0; i < NT; i++) {
        const char *s = nf(tc[i], t[i]);

        CHECK(s != NULL);
        CHECK_EQ_STR(s, "N+1");
    }
    for (i = 0; i < NT; i++)
        tyctx_free(tc[i]);
}

int main(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    TyCtx *tc = tyctx_new(a, in);
    TyHost host = { .self = in, .param_name = param_name };
    Ctx x = { .tc = tc, .in = in };

    tyctx_set_host(tc, &host);

    test_registry_growth(a, in);
    test_commutativity(&x);
    test_cancel(&x);
    test_distribute(&x);
    test_neutral(&x);
    test_fold(&x);
    test_errors(&x);
    test_render_param(&x);

    tyintern_free(tyctx_intern(tc));
    arena_free(a);
    intern_free(in);
    TEST_MAIN_END()
}
