#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "diag.h"
#include "srcmap.h"
#include "sema/infer_int.h"
#include "sema/tyintern.h"
#include "sema/types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Fix {
    SrcMap *m;
    Arena *a;
    Interner *names;
    TyCtx *tc;
    Diags *d;
    Infer *in;
    Pos p;
} Fix;

static void fix_open(Fix *f) {
    f->m = srcmap_new();
    srcmap_add(f->m, "t.craft", "", 0);
    f->a = arena_new();
    f->names = intern_new();
    f->tc = tyctx_new(f->a, f->names);
    f->d = diags_new(f->m);
    f->in = infer_new(f->tc, f->d);
    f->p = (Pos){0, 0};
}

static void fix_close(Fix *f) {
    infer_free(f->in);
    diags_free(f->d);
    tyintern_free(tyctx_intern(f->tc));
    intern_free(f->names);
    arena_free(f->a);
    srcmap_free(f->m);
}

static const Type *prim(Fix *f, PrimKind k) { return ty_prim(f->tc, k); }

static size_t nerr(Fix *f) { return diags_count(f->d, SEV_ERROR); }

static bool has_code(Fix *f, const char *code) {
    char *buf = NULL;
    size_t len = 0;
    FILE *out = open_memstream(&buf, &len);
    bool hit;

    diags_print(f->d, out, false);
    fclose(out);
    hit = strstr(buf, code) != NULL;
    free(buf);
    return hit;
}

/* A field obligation needs a concrete receiver: it stays stuck until the
   receiver prunes to a primitive. */
static ObResult hfield(Infer *in, Oblig *o, void *user) {
    const Type *t;

    (void)in;
    (void)user;
    t = ty_prune(o->a);
    return t && t->kind == TY_PRIM ? OBR_SOLVED : OBR_STUCK;
}

/* Stands in for a handler that makes its receiver concrete as a side effect. */
static ObResult hbind(Infer *in, Oblig *o, void *user) {
    (void)user;
    if (!infer_unify(in, o->a, ty_prim(in->tc, P_I32), (InferOrigin){o->at, "bind"}))
        return OBR_FAILED;
    return OBR_SOLVED;
}

static ObResult hfail(Infer *in, Oblig *o, void *user) {
    (void)in;
    (void)o;
    (void)user;
    return OBR_FAILED;
}

static void t_defer_resolved_later(void) {
    Fix f;
    const Type *v;

    fix_open(&f);
    infer_set_handler(f.in, OB_HAS_FIELD, hfield, NULL);
    v = infer_fresh(f.in, VK_GENERAL, f.p, false);

    infer_defer(f.in, &(Oblig){.k = OB_HAS_FIELD, .at = f.p, .a = v});
    infer_solve(f.in);
    CHECK_EQ_INT(f.in->st.nobs, 1);          /* receiver still free: stuck */
    CHECK_EQ_INT(nerr(&f), 0);

    CHECK(infer_unify(f.in, v, prim(&f, P_I32), (InferOrigin){f.p, "test"}));
    infer_solve(f.in);
    CHECK_EQ_INT(f.in->st.nobs, 0);          /* retry now sees a primitive */
    CHECK_EQ_INT(nerr(&f), 0);
    fix_close(&f);
}

static void t_retry_fixed_point(void) {
    Fix f;
    const Type *v;

    fix_open(&f);
    infer_set_handler(f.in, OB_HAS_FIELD, hfield, NULL);
    infer_set_handler(f.in, OB_USER, hbind, NULL);
    v = infer_fresh(f.in, VK_GENERAL, f.p, false);

    /* field first so the first pass cannot solve it; the user obligation binds
       the receiver, and the next pass resolves the field. */
    infer_defer(f.in, &(Oblig){.k = OB_HAS_FIELD, .at = f.p, .a = v});
    infer_defer(f.in, &(Oblig){.k = OB_USER, .at = f.p, .a = v});

    infer_solve(f.in);
    CHECK_EQ_INT(f.in->st.nobs, 0);
    CHECK(ty_prune(v) == prim(&f, P_I32));
    CHECK_EQ_INT(nerr(&f), 0);
    fix_close(&f);
}

static void t_default_int_and_float(void) {
    Fix f;
    const Type *iv;
    const Type *fv;

    fix_open(&f);
    iv = infer_fresh(f.in, VK_INT, f.p, false);
    fv = infer_fresh(f.in, VK_FLOAT, f.p, false);
    infer_finish(f.in);

    CHECK(ty_prune(iv) == prim(&f, P_I32));
    CHECK(ty_prune(fv) == prim(&f, P_F64));
    CHECK_EQ_INT(nerr(&f), 0);
    CHECK_EQ_U64(infer_nscheme(f.in), 0);
    fix_close(&f);
}

static void t_e313_after_default(void) {
    Fix f;
    const Type *big;
    const Type *ok;
    Oblig o;

    fix_open(&f);
    big = infer_fresh(f.in, VK_INT, f.p, false);
    ok = infer_fresh(f.in, VK_INT, f.p, false);

    o = (Oblig){0};
    o.k = OB_INT_RANGE;
    o.at = f.p;
    o.a = big;
    o.mag = 1ULL << 32;                      /* fits i64, not i32 */
    infer_defer(f.in, &o);

    o = (Oblig){0};
    o.k = OB_INT_RANGE;
    o.at = f.p;
    o.a = ok;
    o.mag = 100;
    infer_defer(f.in, &o);

    infer_finish(f.in);
    CHECK(ty_prune(big) == prim(&f, P_I32)); /* range checked after defaulting */
    CHECK(ty_prune(ok) == prim(&f, P_I32));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E313"));
    fix_close(&f);
}

static void t_e311_stuck_obligation(void) {
    Fix f;

    fix_open(&f);
    /* no field handler registered: the obligation can never run */
    infer_defer(f.in, &(Oblig){.k = OB_HAS_FIELD, .at = f.p, .a = prim(&f, P_I32)});
    infer_finish(f.in);
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E311"));
    fix_close(&f);
}

static void t_e311_free_general_var(void) {
    Fix f;

    fix_open(&f);
    (void)infer_fresh(f.in, VK_GENERAL, f.p, false);
    infer_finish(f.in);
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E311"));
    fix_close(&f);
}

static void t_scheme_not_defaulted_or_reported(void) {
    Fix f;
    const Type *iv;
    const Type *fv;
    const Type *gv;

    fix_open(&f);
    iv = infer_fresh(f.in, VK_INT, f.p, true);
    fv = infer_fresh(f.in, VK_FLOAT, f.p, true);
    gv = infer_fresh(f.in, VK_GENERAL, f.p, true);
    infer_finish(f.in);

    CHECK(ty_prune(iv) == iv);               /* not defaulted */
    CHECK(ty_prune(fv) == fv);
    CHECK(ty_prune(gv) == gv);
    CHECK_EQ_INT(nerr(&f), 0);               /* not reported */
    CHECK_EQ_U64(infer_nscheme(f.in), 3);
    fix_close(&f);
}

static void t_failed_obligation_dropped(void) {
    Fix f;

    fix_open(&f);
    infer_set_handler(f.in, OB_HAS_METHOD, hfail, NULL);
    infer_defer(f.in, &(Oblig){.k = OB_HAS_METHOD, .at = f.p, .a = prim(&f, P_I32)});
    infer_solve(f.in);
    CHECK_EQ_INT(f.in->st.nobs, 0);          /* OBR_FAILED is resolved, not stuck */
    infer_finish(f.in);
    CHECK_EQ_INT(nerr(&f), 0);
    fix_close(&f);
}

int main(void) {
    t_defer_resolved_later();
    t_retry_fixed_point();
    t_default_int_and_float();
    t_e313_after_default();
    t_e311_stuck_obligation();
    t_e311_free_general_var();
    t_scheme_not_defaulted_or_reported();
    t_failed_obligation_dropped();
    TEST_MAIN_END()
}
