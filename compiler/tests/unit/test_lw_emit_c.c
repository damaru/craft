#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "ct/value.h"
#include "lower/emit_int.h"
#include "lower/lower.h"
#include "lower/mono.h"
#include "sir/sir.h"
#include "tyfix.h"

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static SirOperand op_copy(SirBody *b, uint32_t loc, const Type *ty) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_COPY;
    o.place = sir_place_local(b, loc);
    o.ty = ty;
    return o;
}

static SirOperand op_const_i32(Arena *a, const Type *ty, int64_t v) {
    SirOperand o;
    CtVal *cv = arena_alloc(a, sizeof *cv);

    memset(cv, 0, sizeof *cv);
    cv->k = CV_INT;
    cv->bits = 32;
    cv->sgn = true;
    cv->as.i = v;
    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    o.k = cv;
    return o;
}

static void test_ctx_and_public_api(void) {
    TyFix f;
    Arena *a;
    Cw *w;
    Emit e;
    LowerOpts o;
    CheckCx cx;

    tyfix_new(&f);
    a = arena_new();
    w = cw_new(a, f.map, "t.craft", false);
    memset(&cx, 0, sizeof cx);
    cx.tc = f.tc;
    memset(&o, 0, sizeof o);
    o.line_directives = true;
    o.bounds_checks = true;
    o.display_path = "t.craft";
    o.chk = &cx;

    emit_unit_ctx_init(&e, &o, NULL, a, w, NULL, f.diags, NULL);
    CHECK(e.a == a);
    CHECK(e.cw == w);
    CHECK(e.tc == f.tc);
    CHECK(e.mono != NULL);
    CHECK(e.sum != NULL);
    CHECK_EQ_STR(e.display_path, "t.craft");
    CHECK_EQ_STR(e.o ? e.o->display_path : "", "t.craft");
    CHECK(e.strict_cw == NULL);

    e.indent = 1;
    emit_printf(&e, "x = %d;", 3);
    {
        char *out = render(w);

        CHECK(strstr(out, "    x = 3;\n") != NULL);
        free(out);
    }

    CHECK_EQ_STR(emit_type_name(&e, (Type *)f.prim[P_I32]), "int32_t");

    emit_drop(&e, (Type *)f.prim[P_I32], "tmp_0");
    {
        char *out = render(w);

        CHECK(strstr(out, "/* drop */") == NULL);
        free(out);
    }
    emit_drop(&e, (Type *)f.point, "tmp_0");
    {
        char *out = render(w);

        CHECK(strstr(out, "(void)0; /* drop */") != NULL);
        free(out);
    }
    emit_unit_ctx_done(&e);
    CHECK(e.cw == NULL);
    arena_free(a);
    tyfix_free(&f);
}

static void test_rv_other_dispatch(void) {
    TyFix f;
    Arena *a;
    Cw *w;
    Emit e;
    LowerOpts o;
    SirBody *b;
    SirPlace dst, p;
    SirOperand ops[1];
    SirRvalue rv;

    tyfix_new(&f);
    a = arena_new();
    w = cw_new(a, NULL, "t.craft", false);
    ctype_bind(w, f.tc, "t.craft");
    memset(&o, 0, sizeof o);
    o.display_path = "t.craft";
    memset(&e, 0, sizeof e);
    e.a = a;
    e.cw = w;
    e.tc = f.tc;
    e.o = &o;
    e.cfg = NULL;
    e.mono = mono_new(a, &o);
    if (e.mono)
        mono_set_tyctx(e.mono, f.tc);

    b = sir_body_new(a, intern(f.names, "f", 1), SIR_NONE, (Pos){ 0, 0 }, NULL);
    (void)sir_new_local(b, f.prim[P_I32], 0, LF_VAR, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.prim[P_I32], 0, LF_VAR, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.opt_i32, 0, LF_VAR, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.color, 0, LF_VAR, (Pos){ 0, 0 });
    (void)sir_new_local(b, ty_own(f.tc, f.prim[P_I32]), 0, LF_VAR, (Pos){ 0, 0 });
    e.body = b;

    dst = sir_place_local(b, 0);
    p = sir_place_local(b, 1);
    ops[0] = op_copy(b, 1, f.prim[P_I32]);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_USE;
    rv.ty = f.prim[P_I32];
    rv.n = 1;
    rv.ops = ops;
    CHECK(emit_rv_by_kind(&e, &dst, &rv));

    /* payload enum reads .tag */
    p = sir_place_local(b, 2);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_DISCR;
    rv.ty = f.prim[P_I32];
    rv.place = p;
    CHECK(emit_rv_by_kind(&e, &dst, &rv));

    /* payloadless enum is its own discriminant */
    p = sir_place_local(b, 3);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_DISCR;
    rv.ty = f.prim[P_I32];
    rv.place = p;
    CHECK(emit_rv_by_kind(&e, &dst, &rv));

    /* box lowers to a checked calloc */
    p = sir_place_local(b, 4);
    ops[0] = op_const_i32(a, f.prim[P_I32], 7);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_BOX;
    rv.sub = IN_BOX;
    rv.ty = ty_own(f.tc, f.prim[P_I32]);
    rv.n = 1;
    rv.ops = ops;
    CHECK(emit_rv_by_kind(&e, &p, &rv));

    /* closure creation is M6c2's */
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_CLOSURE;
    rv.ty = f.prim[P_I32];
    CHECK(!emit_rv_by_kind(&e, &dst, &rv));

    {
        char *out = render(w);

        CHECK(strstr(out, "tmp_0 = tmp_1;\n") != NULL);
        CHECK(strstr(out, "((int32_t)((tmp_2).tag))") != NULL);
        CHECK(strstr(out, "((int32_t)((tmp_3).tag))") == NULL);
        CHECK(strstr(out, "((int32_t)(tmp_3))") != NULL);
        CHECK(strstr(out, "calloc(1, sizeof(*sc_bx") != NULL);
        CHECK(strstr(out, "SC_TRAP_ALLOC") != NULL);
        CHECK(strstr(out, "*sc_bx") != NULL);
        CHECK(strstr(out, "#include <stdlib.h>") != NULL);
        CHECK(strstr(out, "#include \"craft_trap.h\"") != NULL);
        free(out);
    }
    arena_free(a);
    tyfix_free(&f);
}

int main(void) {
    test_ctx_and_public_api();
    test_rv_other_dispatch();
    TEST_MAIN_END();
}
