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

static bool un(Fix *f, const Type *a, const Type *b) {
    return infer_unify(f->in, a, b, (InferOrigin){f->p, "test"});
}

static void t_mismatch(void) {
    Fix f;

    fix_open(&f);
    CHECK(!un(&f, prim(&f, P_I32), prim(&f, P_F64)));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E300"));
    fix_close(&f);
}

static void t_occurs(void) {
    Fix f;
    const Type *v;
    const Type *deep;

    fix_open(&f);
    v = infer_fresh(f.in, VK_GENERAL, f.p, false);
    deep = ty_ptr(f.tc, ty_ptr(f.tc, v));
    CHECK(!un(&f, v, deep));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E312"));
    CHECK(ty_prune(v) == v);                /* nothing bound on failure */

    /* the occurs check also fires through tuple and function structure */
    {
        const Type *w = infer_fresh(f.in, VK_GENERAL, f.p, false);
        const Type *kid[2];

        kid[0] = prim(&f, P_I32);
        kid[1] = ty_array(f.tc, w, cterm_val(f.tc, 2));
        CHECK(!un(&f, w, ty_tuple(f.tc, kid, 2)));
        CHECK_EQ_INT(nerr(&f), 2);
    }
    fix_close(&f);
}

static void t_literal_vars(void) {
    Fix f;
    const Type *iv;
    const Type *fv;

    fix_open(&f);

    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(iv->var->vk == VK_INT);
    CHECK(un(&f, iv, prim(&f, P_I32)));
    CHECK(ty_prune(iv) == prim(&f, P_I32));
    CHECK_EQ_INT(nerr(&f), 0);

    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(!un(&f, iv, prim(&f, P_F64)));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(ty_prune(iv) == iv);              /* the kind restriction rejects, no bind */

    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(!un(&f, iv, prim(&f, P_BOOL)));
    CHECK_EQ_INT(nerr(&f), 2);

    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(!un(&f, iv, ty_str(f.tc, region_elided(f.tc))));
    CHECK_EQ_INT(nerr(&f), 3);

    /* every fixed-width and C integer counts as an integer */
    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(un(&f, iv, prim(&f, P_U8)));
    CHECK(ty_prune(iv) == prim(&f, P_U8));

    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(un(&f, iv, prim(&f, P_C_INT)));
    CHECK(ty_prune(iv) == prim(&f, P_C_INT));

    fv = infer_fresh(f.in, VK_FLOAT, f.p, false);
    CHECK(fv->var->vk == VK_FLOAT);
    CHECK(un(&f, fv, prim(&f, P_F32)));
    CHECK(ty_prune(fv) == prim(&f, P_F32));

    fv = infer_fresh(f.in, VK_FLOAT, f.p, false);
    CHECK(!un(&f, fv, prim(&f, P_I32)));
    CHECK_EQ_INT(nerr(&f), 4);
    CHECK(ty_prune(fv) == fv);
    fix_close(&f);
}

static void t_regions(void) {
    Fix f;
    const Region *rs;
    const Region *re;
    const Region *rn;
    const Type *i32;
    int decl_a = 0, decl_b = 0;
    const Region *rgs_a[1], *rgs_b[1];
    const Type *args_a[1], *args_b[1];

    fix_open(&f);
    rs = region_static(f.tc);
    re = region_elided(f.tc);
    rn = region_named(f.tc, 0, 7);
    i32 = prim(&f, P_I32);

    CHECK(un(&f, ty_ref(f.tc, rs, i32), ty_ref(f.tc, rn, i32)));
    CHECK(un(&f, ty_mut(f.tc, rn, i32), ty_mut(f.tc, re, i32)));
    CHECK(un(&f, ty_slice(f.tc, rs, i32, false), ty_slice(f.tc, rn, i32, false)));
    CHECK(un(&f, ty_slice(f.tc, re, i32, true), ty_slice(f.tc, rs, i32, true)));
    CHECK(un(&f, ty_str(f.tc, rs), ty_str(f.tc, re)));
    CHECK(un(&f, ty_str(f.tc, rn), ty_str(f.tc, rs)));

    /* lifetime arguments of an ADT are ignored, const and type args are not */
    rgs_a[0] = rs;
    rgs_b[0] = rn;
    args_a[0] = i32;
    args_b[0] = i32;
    CHECK(un(&f, ty_adt(f.tc, &decl_a, args_a, 1, rgs_a, 1, NULL, 0),
             ty_adt(f.tc, &decl_a, args_b, 1, rgs_b, 1, NULL, 0)));
    CHECK(!un(&f, ty_adt(f.tc, &decl_a, args_a, 1, rgs_a, 1, NULL, 0),
              ty_adt(f.tc, &decl_b, args_b, 1, rgs_b, 1, NULL, 0)));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E300"));
    fix_close(&f);
}

static void t_c_int_vs_i32(void) {
    Fix f;

    fix_open(&f);
    CHECK(!un(&f, prim(&f, P_C_INT), prim(&f, P_I32)));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(has_code(&f, "E300"));
    CHECK(un(&f, prim(&f, P_C_INT), prim(&f, P_C_INT)));
    CHECK(!un(&f, prim(&f, P_C_INT), prim(&f, P_C_UINT)));
    CHECK_EQ_INT(nerr(&f), 2);

    /* an integer literal variable accepts either, they stay distinct types */
    {
        const Type *iv = infer_fresh(f.in, VK_INT, f.p, false);

        CHECK(un(&f, iv, prim(&f, P_C_INT)));
        CHECK(ty_prune(iv) == prim(&f, P_C_INT));
        CHECK(ty_prune(iv) != prim(&f, P_I32));
    }
    fix_close(&f);
}

static void t_error_absorbs(void) {
    Fix f;
    const Type *e;
    const Type *v;

    fix_open(&f);
    e = ty_err(f.tc);
    CHECK(un(&f, e, prim(&f, P_I32)));
    CHECK(un(&f, prim(&f, P_I32), e));
    CHECK(un(&f, e, ty_str(f.tc, region_named(f.tc, 0, 1))));
    CHECK(un(&f, ty_ptr(f.tc, e), ty_ptr(f.tc, prim(&f, P_F64))));
    CHECK(un(&f, e, e));
    CHECK_EQ_INT(nerr(&f), 0);

    v = infer_fresh(f.in, VK_GENERAL, f.p, false);
    CHECK(un(&f, v, e));
    CHECK(ty_prune(v) == e);                /* suppression propagates through the var */
    CHECK_EQ_INT(nerr(&f), 0);

    /* an error type also violates a literal kind harmlessly */
    v = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(un(&f, v, e));
    CHECK(ty_prune(v) == e);
    CHECK_EQ_INT(nerr(&f), 0);
    fix_close(&f);
}

/* ST-C3: an error-containing composite must not be able to bind a variable to
   a type that contains it.  The TF_HAS_ERR fast path used to assign the binding
   directly, skipping the occurs check, so the type graph became cyclic and
   every later walk of it (ty_str_buf, ty_zonk, ty_prune chains) recursed
   forever.  The walk below is the check: it hangs before the fix. */
static void t_error_occurs(void) {
    Fix f;
    const Type *v;
    const Type *kids[2];
    const Type *t;
    const Type *zonked;
    char buf[256];

    fix_open(&f);
    v = infer_fresh(f.in, VK_GENERAL, f.p, false);
    kids[0] = v;
    kids[1] = ty_err(f.tc);
    t = ty_tuple(f.tc, kids, 2);
    CHECK(t->flags & TF_HAS_ERR);
    CHECK(un(&f, v, t));                    /* the error stays quiet: no E312 */
    /* Before the fix this zonk - and every other walk of the type graph -
       recursed until the stack ran out: the binding made v contain itself. */
    zonked = ty_zonk(f.tc, v);
    CHECK(zonked != NULL);
    CHECK_EQ_INT(nerr(&f), 0);
    CHECK(ty_prune(v) != t);                /* no binding to the cyclic type */
    CHECK(ty_prune(v) == ty_err(f.tc));     /* the failure is recorded instead */
    ty_str_buf(f.tc, v, buf, sizeof buf);   /* terminates */
    fix_close(&f);
}

static void t_var_generality(void) {
    Fix f;
    const Type *g;
    const Type *iv;
    const Type *a;
    const Type *b;

    fix_open(&f);

    /* the more general variable is bound, the literal variable stays free */
    g = infer_fresh(f.in, VK_GENERAL, f.p, false);
    iv = infer_fresh(f.in, VK_INT, f.p, false);
    CHECK(un(&f, g, iv));
    CHECK(ty_prune(g) == iv);
    CHECK(ty_prune(iv) == iv);
    CHECK_EQ_INT(nerr(&f), 0);

    /* the literal kind is still enforced through the chain */
    CHECK(!un(&f, g, prim(&f, P_F64)));
    CHECK_EQ_INT(nerr(&f), 1);
    CHECK(un(&f, g, prim(&f, P_I32)));
    CHECK(ty_prune(g) == prim(&f, P_I32));
    CHECK(ty_prune(iv) == prim(&f, P_I32));

    /* argument order does not matter */
    iv = infer_fresh(f.in, VK_INT, f.p, false);
    g = infer_fresh(f.in, VK_GENERAL, f.p, false);
    CHECK(un(&f, iv, g));
    CHECK(ty_prune(iv) == iv);
    CHECK(ty_prune(g) == iv);

    /* int and float variables conflict directly */
    CHECK(!un(&f, infer_fresh(f.in, VK_INT, f.p, false),
              infer_fresh(f.in, VK_FLOAT, f.p, false)));
    CHECK_EQ_INT(nerr(&f), 2);
    CHECK(has_code(&f, "E300"));

    /* two general variables: one binds to the other, then to a concrete type */
    a = infer_fresh(f.in, VK_GENERAL, f.p, false);
    b = infer_fresh(f.in, VK_GENERAL, f.p, false);
    CHECK(un(&f, a, b));
    CHECK(ty_prune(a) == b || ty_prune(b) == a);
    CHECK(un(&f, a, prim(&f, P_BOOL)));
    CHECK(ty_prune(a) == prim(&f, P_BOOL));
    CHECK(ty_prune(b) == prim(&f, P_BOOL));
    CHECK_EQ_INT(nerr(&f), 2);
    fix_close(&f);
}

int main(void) {
    t_mismatch();
    t_occurs();
    t_literal_vars();
    t_regions();
    t_c_int_vs_i32();
    t_error_absorbs();
    t_error_occurs();
    t_var_generality();
    TEST_MAIN_END()
}
