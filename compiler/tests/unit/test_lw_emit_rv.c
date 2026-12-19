#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "lower/emit_int.h"
#include "sir/sir.h"
#include "tyfix.h"

/* ---- stubs for the sibling modules absent in a unit build ---- */

const Type *mono_ty(const Mono *m, const Type *t) { (void)m; return t; }
const char *name_escape(Arena *a, const char *id, const NameSet *hdr) {
    (void)a;
    (void)hdr;
    return id;
}
const char *name_def(Emit *e, const struct HirDef *d) {
    (void)e;
    (void)d;
    return "g_global";
}
const char *name_local(Emit *e, const SirLocalDecl *local, uint32_t idx) {
    char b[24];

    (void)local;
    snprintf(b, sizeof b, "l_%u", idx);
    return arena_strndup(cw_arena(e->cw), b, strlen(b));
}
RestrictQual restrict_param(Emit *e, const struct HirDef *fn, const Type *pt) {
    (void)e;
    (void)fn;
    (void)pt;
    return RSQ_NONE;
}
const char *emit_fn_attrs(Emit *e, const struct HirDef *fn) {
    (void)e;
    (void)fn;
    return "";
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static int count(const char *hay, const char *needle) {
    const char *p = hay;
    int n = 0;
    size_t k = strlen(needle);

    while ((p = strstr(p, needle)) != NULL) {
        n++;
        p += k;
    }
    return n;
}

static SirProj proj(uint8_t kind, uint32_t idx, SirLocal key, const Type *src) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = kind;
    pr.idx = idx;
    pr.key = key;
    pr.ty = src;
    return pr;
}

static SirPlace mkp(SirBody *b, uint32_t loc, const SirProj *prs, uint32_t n) {
    SirPlace p = sir_place_local(b, loc);
    uint32_t i;

    for (i = 0; i < n; i++)
        p = sir_place_proj(b, p, prs[i]);
    return p;
}

static SirOperand op_copy(SirBody *b, uint32_t loc, const Type *ty) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_COPY;
    o.place = sir_place_local(b, loc);
    o.ty = ty;
    return o;
}

static SirOperand op_const(Arena *a, const Type *ty, uint64_t mag) {
    SirOperand o;
    CtVal *v = arena_alloc(a, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = CV_INT;
    v->bits = 64;
    v->sgn = false;
    v->as.i = (int64_t)mag;
    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    o.k = v;
    return o;
}

int main(void) {
    TyFix f;
    Arena *a;
    Cw *w;
    Emit e;
    LowerOpts o;
    SirBody *b;
    const Type *ref_i32, *ptr_point, *f64;
    char *out;
    uint32_t i;

    tyfix_new(&f);
    a = arena_new();
    w = cw_new(a, NULL, "t.sc", false);
    ctype_bind(w, f.tc, "t.sc");
    cw_set_tyctx(w, f.tc);

    memset(&e, 0, sizeof e);
    memset(&o, 0, sizeof o);
    o.display_path = "t.sc";
    o.bounds_checks = true;
    e.a = a;
    e.cw = w;
    e.o = &o;
    e.tc = f.tc;
    e.indent = 1;

    ref_i32 = ty_ref(f.tc, region_elided(f.tc), f.prim[P_I32]);
    ptr_point = ty_ptr(f.tc, f.point);
    f64 = f.prim[P_F64];

    b = sir_body_new(a, intern(f.names, "f", 1), SIR_NONE, (Pos){ 0, 0 }, NULL);
    for (i = 0; i < 14; i++)
        (void)sir_new_local(b, f.prim[P_I32], 0, LF_VAR, (Pos){ 0, 0 });
    /* overwrite the typed slots used by the tests */
    b->locals[2].ty = f.array_i32_4;
    b->locals[4].ty = f.point;
    b->locals[5].ty = f.ptr_i32;
    b->locals[6].ty = f.slice_i32;
    b->locals[7].ty = f64;
    b->locals[8].ty = f.color;
    b->locals[9].ty = f.opt_i32;
    b->locals[10].ty = ref_i32;
    b->locals[11].ty = ty_own(f.tc, f.prim[P_I32]);
    b->locals[12].ty = ptr_point;
    b->locals[13].ty = f.prim[P_BOOL];
    b->nargs = 0;
    e.body = b;

    /* ---- places ---- */
    {
        SirProj p1[1];
        SirProj p2[2];
        SirPlace pl;

        p1[0] = proj(PJ_FIELD, 1, SIR_NONE, f.point);
        pl = mkp(b, 4, p1, 1);
        CHECK_EQ_STR(emit_place_text(&e, &pl), "(l_4).y");

        p2[0] = proj(PJ_DEREF, 0, SIR_NONE, ptr_point);
        p2[1] = proj(PJ_FIELD, 0, SIR_NONE, f.point);
        pl = mkp(b, 12, p2, 2);
        CHECK_EQ_STR(emit_place_text(&e, &pl), "(l_12)->x");

        p1[0] = proj(PJ_INDEX, 2, SIR_NONE, f.array_i32_4);
        pl = mkp(b, 2, p1, 1);
        CHECK_EQ_STR(emit_place_text(&e, &pl), "(l_2).a[((size_t)2u)]");

        p1[0] = proj(PJ_INDEX, 0, 3, f.array_i32_4);
        pl = mkp(b, 2, p1, 1);
        CHECK(strstr(emit_place_text(&e, &pl),
                     "sc_H5indexGP3i32E(l_3, (size_t)(4u), sc_H4file, 1u, 1u)") != NULL);
        CHECK(strstr(emit_place_text(&e, &pl), ").a[") != NULL);

        p1[0] = proj(PJ_INDEX, 0, 3, f.slice_i32);
        pl = mkp(b, 6, p1, 1);
        CHECK(strstr(emit_place_text(&e, &pl), ").ptr[") != NULL);
        CHECK(strstr(emit_place_text(&e, &pl), ").len") != NULL);

        p1[0] = proj(PJ_DOWNCAST, 0, SIR_NONE, f.opt_i32);
        pl = mkp(b, 9, p1, 1);
        CHECK_EQ_STR(emit_place_text(&e, &pl), "(l_9).payload.Some");
        CHECK(emit_place_type(&e, &pl) == f.prim[P_I32]);
    }

    /* ---- operands, binary, unary ---- */
    {
        SirOperand ops[2];
        SirRvalue rv;
        SirPlace dst = sir_place_local(b, 0);

        rv = (SirRvalue){ 0 };
        memset(&rv, 0, sizeof rv);
        ops[0] = op_copy(b, 1, f.prim[P_I32]);
        rv.kind = RV_USE;
        rv.ty = f.prim[P_I32];
        rv.n = 1;
        rv.ops = ops;
        (void)emit_rv_use(&e, &dst, &rv);

        ops[0] = op_const(a, f.prim[P_I32], 5);
        rv.kind = RV_USE;
        (void)emit_rv_use(&e, &dst, &rv);

        ops[0] = op_copy(b, 1, f.prim[P_I32]);
        ops[1] = op_const(a, f.prim[P_I32], 5);
        rv.kind = RV_BINARY;
        rv.sub = BIN_ADD;
        rv.n = 2;
        (void)emit_rv_arith(&e, &dst, &rv);

        rv.sub = BIN_DIV;
        (void)emit_rv_arith(&e, &dst, &rv);

        rv.sub = BIN_SHL;
        (void)emit_rv_arith(&e, &dst, &rv);

        rv.sub = BIN_LT;
        rv.ty = f.prim[P_BOOL];
        (void)emit_rv_arith(&e, &dst, &rv);

        ops[0] = op_copy(b, 5, f.ptr_i32);
        ops[1] = op_copy(b, 5, f.ptr_i32);
        rv.sub = BIN_EQ;
        (void)emit_rv_arith(&e, &dst, &rv);

        ops[0] = op_copy(b, 7, f64);
        ops[1] = op_copy(b, 7, f64);
        rv.sub = BIN_ADD;
        rv.ty = f64;
        (void)emit_rv_arith(&e, &dst, &rv);

        ops[0] = op_copy(b, 1, f.prim[P_I32]);
        rv.kind = RV_UNARY;
        rv.ty = f.prim[P_I32];
        rv.sub = UN_NEG;
        rv.n = 1;
        (void)emit_rv_unop(&e, &dst, &rv);

        rv.sub = UN_BITNOT;
        (void)emit_rv_unop(&e, &dst, &rv);

        ops[0] = op_copy(b, 13, f.prim[P_BOOL]);
        rv.ty = f.prim[P_BOOL];
        rv.sub = UN_NOT;
        (void)emit_rv_unop(&e, &dst, &rv);
    }

    /* ---- casts ---- */
    {
        SirOperand ops[1];
        SirRvalue rv;
        SirPlace dst = sir_place_local(b, 0);

        memset(&rv, 0, sizeof rv);
        rv.kind = RV_CAST;
        rv.sub = SCK_NUMERIC;
        rv.n = 1;
        rv.ops = ops;

        ops[0] = op_copy(b, 1, f.prim[P_I32]);
        rv.ty = f.prim[P_I8];
        (void)emit_rv_cast(&e, &dst, &rv);

        rv.ty = f.prim[P_U32];
        (void)emit_rv_cast(&e, &dst, &rv);

        ops[0] = op_copy(b, 7, f64);
        rv.ty = f.prim[P_I32];
        (void)emit_rv_cast(&e, &dst, &rv);

        ops[0] = op_copy(b, 5, f.ptr_i32);
        rv.sub = SCK_RAW_TO_BORROW;
        rv.ty = ref_i32;
        (void)emit_rv_cast(&e, &dst, &rv);
    }

    /* ---- references ---- */
    {
        SirRvalue rv;
        SirPlace dst = sir_place_local(b, 10);

        memset(&rv, 0, sizeof rv);
        rv.kind = RV_REF;
        rv.sub = SB_SHARED;
        rv.ty = ref_i32;
        rv.place = sir_place_local(b, 1);
        (void)emit_rv_ref(&e, &dst, &rv);

        rv.place = sir_place_local(b, 11);
        (void)emit_rv_ref(&e, &dst, &rv);
    }

    /* ---- aggregates ---- */
    {
        SirOperand ops[2];
        SirRvalue rv;
        SirPlace dst;

        memset(&rv, 0, sizeof rv);
        rv.kind = RV_AGG;
        rv.ops = ops;

        dst = sir_place_local(b, 4);
        rv.sub = SAG_STRUCT;
        rv.ty = f.point;
        rv.n = 2;
        ops[0] = op_const(a, f.prim[P_I32], 1);
        ops[1] = op_const(a, f.prim[P_I32], 2);
        (void)emit_rv_aggr(&e, &dst, &rv);

        dst = sir_place_local(b, 9);
        rv.sub = SAG_VARIANT;
        rv.ty = f.opt_i32;
        rv.n = 2;
        ops[0] = op_const(a, f.opt_i32, 0);
        ops[1] = op_const(a, f.prim[P_I32], 7);
        (void)emit_rv_aggr(&e, &dst, &rv);

        dst = sir_place_local(b, 8);
        rv.sub = SAG_VARIANT;
        rv.ty = f.color;
        rv.n = 1;
        ops[0] = op_const(a, f.color, 1);
        (void)emit_rv_aggr(&e, &dst, &rv);

        dst = sir_place_local(b, 2);
        rv.sub = SAG_ARRAY;
        rv.ty = f.array_i32_4;
        rv.n = 2;
        ops[0] = op_const(a, f.prim[P_I32], 1);
        ops[1] = op_const(a, f.prim[P_I32], 2);
        (void)emit_rv_aggr(&e, &dst, &rv);
    }

    /* ---- len and string literal ---- */
    {
        SirRvalue rv;
        SirPlace dst = sir_place_local(b, 0);
        SirOperand ops[1];
        CtVal sv;

        memset(&rv, 0, sizeof rv);
        rv.kind = RV_LEN;
        rv.ty = f.prim[P_USIZE];
        rv.place = sir_place_local(b, 2);
        (void)emit_rv_slice(&e, &dst, &rv);
        rv.place = sir_place_local(b, 6);
        (void)emit_rv_slice(&e, &dst, &rv);

        memset(&sv, 0, sizeof sv);
        sv.k = CV_STR;
        sv.as.s.p = "hi";
        sv.as.s.n = 2;
        memset(&ops, 0, sizeof ops);
        ops[0].kind = SO_CONST;
        ops[0].ty = f.str;
        ops[0].k = &sv;
        memset(&rv, 0, sizeof rv);
        rv.kind = RV_USE;
        rv.ty = f.str;
        rv.n = 1;
        rv.ops = ops;
        (void)emit_rv_use(&e, &dst, &rv);
    }

    out = render(w);
    CHECK(strstr(out, "l_0 = l_1;\n") != NULL);
    CHECK(strstr(out, "l_0 = ((int32_t)5);\n") != NULL);
    CHECK(strstr(out, "(uint32_t)(l_1) + (uint32_t)(((int32_t)5))") != NULL);
    CHECK(strstr(out, "sc_H3divGP3i32E(l_1, ((int32_t)5), sc_H4file,") != NULL);
    CHECK(strstr(out, "sc_H3shlGP3i32P3i32E(") != NULL);
    CHECK(strstr(out, "((bool)((l_1) < (") != NULL);
    CHECK(strstr(out, "((bool)((l_5) == (l_5)))") != NULL);
    CHECK(strstr(out, "((double)((l_7) + (l_7)))") != NULL);
    CHECK(strstr(out, "((int32_t)((uint32_t)0 - (uint32_t)(l_1)))") != NULL);
    CHECK(strstr(out, "((int32_t)(~(uint32_t)(l_1)))") != NULL);
    CHECK(strstr(out, "((bool)(!(l_13)))") != NULL);
    CHECK(strstr(out, "sc_H4castGP3i32P2i8E(l_1, sc_H4file,") != NULL);
    CHECK(strstr(out, "((uint32_t)(l_1))") != NULL);
    CHECK(strstr(out, "sc_H3f2iGP3i32P3f64E(l_7, sc_H4file,") != NULL);
    CHECK(strstr(out, "((int32_t *)(l_5))") != NULL);
    CHECK(strstr(out, "l_10 = ((int32_t *)(&(l_1)));") != NULL);
    CHECK(strstr(out, "l_10 = ((int32_t *)(l_11));") != NULL);
    CHECK(strstr(out, "{ .x = ((int32_t)1), .y = ((int32_t)2) }") != NULL);
    CHECK(strstr(out, ".tag = (uint8_t)0, .payload = { .Some = ((int32_t)7) }") != NULL);
    CHECK(strstr(out, "{ .a = { ((int32_t)1), ((int32_t)2) } }") != NULL);
    CHECK(strstr(out, "public_never") == NULL);
    CHECK(strstr(out, "l_0 = ((size_t)(4u));") != NULL);
    CHECK(strstr(out, "l_0 = ((size_t)((l_6).len));") != NULL);
    CHECK(strstr(out, "((sc_str){ (const uint8_t *)\"hi\", (size_t)2u })") != NULL);
    CHECK_EQ_INT(count(out, "static inline int32_t sc_H3divGP3i32E"), 1);
    free(out);

    tyfix_free(&f);
    arena_free(a);
    TEST_MAIN_END();
}
