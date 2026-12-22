#define _POSIX_C_SOURCE 200809L
/* M5c c13 unit checks: lifetime elision (src/check/elide.c).
 * Spec examples: SliceIter with two fresh lifetimes, the single borrow
 * parameter and self rules, ambiguous E010, requirement-operation elision,
 * and own/ptr/gc/value results that carry no argument lifetime. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "arena.h"
#include "base/codes.h"
#include "diag.h"
#include "intern.h"
#include "srcmap.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/types.h"
#include "check/check.h"
#include "check/sig.h"

typedef struct Ef {
    Arena *a;
    Interner *in;
    Sema sema;
    CheckCx cx;
    Diags *d;
    SrcMap *sm;
    FileId fa;
} Ef;

static void ef_init(Ef *e) {
    static const char *txt = "fn f\nfn g\nfn h\n";

    memset(e, 0, sizeof *e);
    e->a = arena_new();
    e->in = intern_new();
    e->sm = srcmap_new();
    e->fa = srcmap_add(e->sm, "a.craft", txt, strlen(txt));
    e->sema.arena = e->a;
    e->sema.in = e->in;
    e->d = diags_new(e->sm);
    e->cx.sema = &e->sema;
    e->cx.diags = e->d;
}

static void ef_free(Ef *e) {
    diags_free(e->d);
    srcmap_free(e->sm);
    intern_free(e->in);
    arena_free(e->a);
    memset(e, 0, sizeof *e);
}

static const Region *rg_new(Arena *a, RegionKind k, Sym name, uint32_t idx) {
    Region *r = (Region *)arena_alloc(a, sizeof *r);

    memset(r, 0, sizeof *r);
    r->k = k;
    r->name = name;
    r->idx = idx;
    return r;
}

static const Type *ty_new(Arena *a, TyKind k) {
    Type *t = (Type *)arena_alloc(a, sizeof *t);

    memset(t, 0, sizeof *t);
    t->kind = (uint8_t)k;
    t->shape = t;
    return t;
}

static const Type *ty_param_mk(Arena *a, uint32_t idx) {
    Type *t = (Type *)ty_new(a, TY_PARAM);

    t->idx = idx;
    return t;
}

static const Type *ty_ref_mk(Arena *a, const Region *r, const Type *elem) {
    Type *t = (Type *)ty_new(a, TY_REF);

    t->rg = r;
    t->elem = elem;
    return t;
}

static const Type *ty_mut_mk(Arena *a, const Region *r, const Type *elem) {
    Type *t = (Type *)ty_new(a, TY_MUT);

    t->rg = r;
    t->elem = elem;
    return t;
}

static const Type *ty_wrap_mk(Arena *a, TyKind k, const Type *elem) {
    Type *t = (Type *)ty_new(a, k);

    t->elem = elem;
    return t;
}

/* SliceIter(_, T): a struct declaration with one lifetime argument and one
 * type argument. */
static const Type *ty_sliceiter(Arena *a, const Region *r_elided,
                                const Type *T) {
    Type *t = (Type *)ty_new(a, TY_ADT);
    const Region **rgs = (const Region **)arena_alloc(a, sizeof *rgs);
    const Type **kids = (const Type **)arena_alloc(a, sizeof *kids);

    rgs[0] = r_elided;
    kids[0] = T;
    t->nrg = 1;
    t->rgs = rgs;
    t->n = 1;
    t->kids = kids;
    return t;
}

static const Type *ty_fn_mk(Arena *a, const Type *const *params, uint32_t n,
                            const Type *ret) {
    Type *t = (Type *)ty_new(a, TY_FN);
    const Type **kids = NULL;
    uint32_t i;

    if (n) {
        kids = (const Type **)arena_alloc(a, (size_t)n * sizeof *kids);
        for (i = 0; i < n; i++)
            kids[i] = params[i];
    }
    t->n = n;
    t->kids = (const Type *const *)kids;
    t->elem = ret;
    return t;
}

static HirDef *mk_def(Ef *e, DefKind kind, const Type *fnty) {
    HirDef *d = (HirDef *)arena_alloc(e->a, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = kind;
    d->ty = fnty;
    d->pos.file = e->fa;
    d->pos.off = 0;
    return d;
}

static char *diag_text(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    diags_print(d, m, true);
    fclose(m);
    return buf;
}

static void expect_slot(const SigSlots *ss, uint32_t i, SigSlotKind kind,
                        uint32_t idx, const char *tag) {
    if (i >= ss->n || !ss->s) {
        fprintf(stderr, "[%s] slot %u missing (n=%u)\n", tag, i, ss->n);
        sc_fails++;
        return;
    }
    if (ss->s[i].kind != (uint8_t)kind) {
        fprintf(stderr, "[%s] slot %u kind %u want %u\n", tag, i,
                (unsigned)ss->s[i].kind, (unsigned)kind);
        sc_fails++;
        return;
    }
    if (kind != SG_STATIC && ss->s[i].idx != idx) {
        fprintf(stderr, "[%s] slot %u idx %u want %u\n", tag, i,
                (unsigned)ss->s[i].idx, (unsigned)idx);
        sc_fails++;
    }
}

static void test_sliceiter_two_fresh(void) {
    Ef e;
    const Region *re;
    const Type *T, *iter, *param, *ret, *fnty;
    HirDef *def;
    SirSig *sig;

    ef_init(&e);
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    iter = ty_sliceiter(e.a, re, T);
    param = ty_ref_mk(e.a, re, iter);
    ret = ty_ref_mk(e.a, re, T);
    fnty = ty_fn_mk(e.a, &param, 1, ret);
    def = mk_def(&e, DK_METHOD, fnty);
    sig = sig_elide(&e.cx, def, e.d);
    CHECK(sig != NULL);
    CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
    if (sig) {
        CHECK_EQ_INT(sig->nlife, 2);
        CHECK_EQ_INT(sig->nparam, 1);
        CHECK_EQ_INT(sig->recv, 2);          /* self: ref(...) */
        CHECK_EQ_INT(sig->pslots[0].n, 3);
        expect_slot(&sig->pslots[0], 0, SG_LIFE, 0, "sliceiter");
        expect_slot(&sig->pslots[0], 1, SG_LIFE, 1, "sliceiter");
        expect_slot(&sig->pslots[0], 2, SG_TPARAM, 0, "sliceiter");
        CHECK_EQ_INT(sig->rslots.n, 2);
        expect_slot(&sig->rslots, 0, SG_LIFE, 0, "sliceiter result");
        expect_slot(&sig->rslots, 1, SG_TPARAM, 0, "sliceiter result");
    }
    ef_free(&e);
}

static void test_single_borrow_param(void) {
    Ef e;
    const Region *re;
    const Type *T, *refT, *fnty;
    HirDef *def;
    SirSig *sig;

    ef_init(&e);
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    refT = ty_ref_mk(e.a, re, T);
    fnty = ty_fn_mk(e.a, &refT, 1, refT);
    def = mk_def(&e, DK_FN, fnty);
    sig = sig_elide(&e.cx, def, e.d);
    CHECK(sig != NULL);
    CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
    if (sig) {
        CHECK_EQ_INT(sig->nlife, 1);
        CHECK_EQ_INT(sig->nparam, 1);
        CHECK_EQ_INT(sig->recv, 0);
        CHECK_EQ_INT(sig->pslots[0].n, 2);
        expect_slot(&sig->pslots[0], 0, SG_LIFE, 0, "single param");
        expect_slot(&sig->pslots[0], 1, SG_TPARAM, 0, "single param");
        CHECK_EQ_INT(sig->rslots.n, 2);
        expect_slot(&sig->rslots, 0, SG_LIFE, 0, "single result");
        expect_slot(&sig->rslots, 1, SG_TPARAM, 0, "single result");
    }
    ef_free(&e);
}

static void test_self_rule(void) {
    Ef e;
    const Region *re;
    const Type *T, *refT, *mutT, *params[2], *fnty;
    HirDef *def;
    SirSig *sig;

    ef_init(&e);
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    refT = ty_ref_mk(e.a, re, T);
    mutT = ty_mut_mk(e.a, re, T);
    params[0] = refT;
    params[1] = refT;
    fnty = ty_fn_mk(e.a, params, 2, refT);
    def = mk_def(&e, DK_METHOD, fnty);
    sig = sig_elide(&e.cx, def, e.d);
    CHECK(sig != NULL);
    CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
    if (sig) {
        CHECK_EQ_INT(sig->nlife, 2);
        CHECK_EQ_INT(sig->recv, 2);
        CHECK_EQ_INT(sig->pslots[0].n, 2);
        CHECK_EQ_INT(sig->pslots[1].n, 2);
        expect_slot(&sig->pslots[0], 0, SG_LIFE, 0, "self rcvr");
        expect_slot(&sig->pslots[1], 0, SG_LIFE, 1, "self other param");
        CHECK_EQ_INT(sig->rslots.n, 2);
        expect_slot(&sig->rslots, 0, SG_LIFE, 0, "self result");
        expect_slot(&sig->rslots, 1, SG_TPARAM, 0, "self result");
    }
    /* mut receiver supplies its outer borrow lifetime too. */
    {
        const Type *ret = ty_ref_mk(e.a, re, T);
        const Type *mty = ty_fn_mk(e.a, &mutT, 1, ret);
        HirDef *md = mk_def(&e, DK_METHOD, mty);
        SirSig *ms = sig_elide(&e.cx, md, e.d);

        CHECK(ms != NULL);
        if (ms) {
            CHECK_EQ_INT(ms->recv, 3);
            CHECK_EQ_INT(ms->nlife, 1);
            expect_slot(&ms->rslots, 0, SG_LIFE, 0, "mut self result");
        }
    }
    ef_free(&e);
}

static void expect_e010(Ef *e, HirDef *def, const char *needle,
                        const char *tag) {
    SirSig *sig;

    diags_free(e->d);
    e->d = diags_new(e->sm);
    e->cx.diags = e->d;
    sig = sig_elide(&e->cx, def, e->d);

    CHECK(sig == NULL);
    CHECK_EQ_INT((int)diags_count(e->d, SEV_ERROR), 1);
    {
        char *s = diag_text(e->d);

        CHECK(s != NULL && strstr(s, "E010") != NULL);
        CHECK(s != NULL && strstr(s, needle) != NULL);
        if (!s || strstr(s, "E010") == NULL || strstr(s, needle) == NULL)
            fprintf(stderr, "[%s] unexpected diagnostic: %s\n", tag, s ? s : "(null)");
        free(s);
    }
    (void)e;
}

static void test_ambiguous_e010(void) {
    Ef e;
    const Region *re;
    const Type *T, *refT, *iter, *ret;

    ef_init(&e);
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    refT = ty_ref_mk(e.a, re, T);
    ret = ty_ref_mk(e.a, re, T);

    /* Two borrow parameters, no self: ambiguous. */
    {
        const Type *params[2];
        HirDef *def;

        params[0] = refT;
        params[1] = refT;
        def = mk_def(&e, DK_FN, ty_fn_mk(e.a, params, 2, ret));
        expect_e010(&e, def, "more than one parameter carries a borrow",
                    "two borrows");
    }
    /* One borrow parameter with two lifetimes: ambiguous. */
    {
        const Type *param;
        HirDef *def;

        iter = ty_sliceiter(e.a, re, T);
        param = ty_ref_mk(e.a, re, iter);
        def = mk_def(&e, DK_FN, ty_fn_mk(e.a, &param, 1, ret));
        expect_e010(&e, def, "only borrow parameter has more than one lifetime",
                    "two lifetimes one param");
    }
    /* No borrow parameter at all. */
    {
        HirDef *def = mk_def(&e, DK_FN, ty_fn_mk(e.a, &T, 1, ret));

        expect_e010(&e, def, "no borrow parameter", "no borrow");
    }
    ef_free(&e);
}

static void test_requirement_op_elision(void) {
    Ef e;
    GenCtx g;
    const Region *re;
    const Type *T, *refT, *fnty;
    HirDef *op;
    SirSig *sig;

    ef_init(&e);
    memset(&g, 0, sizeof g);
    e.cx.gen = &g;                    /* a zeroed GenCtx has no requirement table */
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    refT = ty_ref_mk(e.a, re, T);
    fnty = ty_fn_mk(e.a, &refT, 1, refT);
    op = mk_def(&e, DK_REQ_OP, fnty);
    sig = sig_elide(&e.cx, op, e.d);
    CHECK(sig != NULL);
    CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
    if (sig) {
        CHECK_EQ_INT(sig->nlife, 1);
        CHECK_EQ_INT(sig->nparam, 1);
        expect_slot(&sig->pslots[0], 0, SG_LIFE, 0, "req op param");
        expect_slot(&sig->pslots[0], 1, SG_TPARAM, 0, "req op param");
        expect_slot(&sig->rslots, 0, SG_LIFE, 0, "req op result");
        expect_slot(&sig->rslots, 1, SG_TPARAM, 0, "req op result");
    }
    /* The same result-ambiguity rule applies to requirement operations. */
    {
        const Type *params[2];
        HirDef *bad = mk_def(&e, DK_REQ_OP, NULL);

        params[0] = refT;
        params[1] = refT;
        bad->ty = ty_fn_mk(e.a, params, 2, refT);
        CHECK(sig_elide(&e.cx, bad, e.d) == NULL);
        CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 1);
        {
            char *s = diag_text(e.d);

            CHECK(s != NULL && strstr(s, "E010") != NULL);
            free(s);
        }
    }
    ef_free(&e);
}

static void test_value_results(void) {
    Ef e;
    const Region *re;
    const Type *T, *refT;
    const TyKind kinds[3] = { TY_OWN, TY_PTR, TY_GC };
    uint32_t k;

    ef_init(&e);
    re = rg_new(e.a, RG_ELIDED, 0, 0);
    T = ty_param_mk(e.a, 0);
    refT = ty_ref_mk(e.a, re, T);
    for (k = 0; k < 3; k++) {
        const Type *ret = ty_wrap_mk(e.a, kinds[k], T);
        HirDef *def = mk_def(&e, DK_FN, ty_fn_mk(e.a, &refT, 1, ret));
        SirSig *sig = sig_elide(&e.cx, def, e.d);

        CHECK(sig != NULL);
        CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
        if (sig) {
            CHECK_EQ_INT(sig->nlife, 1);       /* only the parameter lifetime */
            CHECK_EQ_INT(sig->rslots.n, 1);
            expect_slot(&sig->rslots, 0, SG_TPARAM, 0, "value result");
        }
    }
    /* A value result with no borrow parameter needs no lifetime at all. */
    {
        const Type *ret = ty_wrap_mk(e.a, TY_OWN, T);
        HirDef *def = mk_def(&e, DK_FN, ty_fn_mk(e.a, &T, 1, ret));
        SirSig *sig = sig_elide(&e.cx, def, e.d);

        CHECK(sig != NULL);
        CHECK_EQ_INT((int)diags_count(e.d, SEV_ERROR), 0);
        if (sig) {
            CHECK_EQ_INT(sig->nlife, 0);
            CHECK_EQ_INT(sig->rslots.n, 1);
            expect_slot(&sig->rslots, 0, SG_TPARAM, 0, "own result no borrow");
        }
    }
    ef_free(&e);
}

int main(void) {
    test_sliceiter_two_fresh();
    test_single_borrow_param();
    test_self_rule();
    test_ambiguous_e010();
    test_requirement_op_elision();
    test_value_results();
    TEST_MAIN_END();
}
