#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "ct/value.h"
#include "lower/cnames.h"
#include "lower/consts.h"
#include "lower/ctype.h"
#include "lower/emit_int.h"
#include "lower/lower.h"
#include "lower/mangle.h"
#include "lower/names.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/types.h"
#include "tyfix.h"

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static const char *has(const char *hay, const char *needle) {
    const char *p = strstr(hay, needle);

    if (p == NULL) {
        fprintf(stderr, "missing text: %s\n", needle);
        sc_fails++;
    }
    return p;
}

static void test_names(void) {
    Arena *a = arena_new();
    Interner *in = NULL;
    TyFix f;
    Cw *w;
    Emit e;
    Module mod;
    HirUnit unit;
    HirDef fn, ty, meth, foreign_d, exp_d, field;
    HirDef local_d;
    SirLocalDecl loc;
    NameSet *hdr;
    const Type *targs[1];
    const ConstTerm *cargs[1];
    Inst inst;
    ConstTerm cneg;

    tyfix_new(&f);
    in = f.names;
    w = cw_new(a, NULL, "other.craft", false);
    ctype_bind(w, f.tc, "other.craft");
    memset(&e, 0, sizeof e);
    e.cw = w;
    e.tc = f.tc;
    memset(&mod, 0, sizeof mod);
    mod.rel = "geom/shapes.craft";
    memset(&unit, 0, sizeof unit);
    unit.mod = &mod;

    memset(&ty, 0, sizeof ty);
    ty.kind = DK_STRUCT;
    ty.name = intern(in, "Circle", 6);
    ty.unit = &unit;
    memset(&meth, 0, sizeof meth);
    meth.kind = DK_METHOD;
    meth.name = intern(in, "area", 4);
    meth.parent = &ty;
    meth.unit = &unit;
    CHECK_EQ_STR(name_def(&e, &meth), "sc_U4geomU6shapesU5craftT6CircleM4area");

    mod.rel = "main.craft";
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(in, "int", 3);
    fn.unit = &unit;
    CHECK_EQ_STR(name_def(&e, &fn), "sc_U4mainU5craftF3int");

    /* exact names */
    memset(&foreign_d, 0, sizeof foreign_d);
    foreign_d.kind = DK_FOREIGN_FN;
    foreign_d.name = intern(in, "puts", 4);
    foreign_d.as.fn.cname = "puts";
    CHECK_EQ_STR(name_def(&e, &foreign_d), "puts");
    CHECK_EQ_STR(name_exact(&foreign_d), "puts");
    memset(&exp_d, 0, sizeof exp_d);
    exp_d.kind = DK_FN;
    exp_d.flags = DF_EXPORT_C;
    exp_d.name = intern(in, "exposed", 7);
    exp_d.as.fn.cname = "c_exposed";
    CHECK_EQ_STR(name_def(&e, &exp_d), "c_exposed");
    CHECK_EQ_STR(name_exact(&exp_d), "c_exposed");

    /* keyword / header-name escaping for fields and locals */
    hdr = nameset_new(a);
    nameset_add(hdr, "errno");
    e.hdr = hdr;
    memset(&field, 0, sizeof field);
    field.kind = DK_FIELD;
    field.name = intern(in, "int", 3);
    CHECK_EQ_STR(name_field(&e, &field), "sc_Xint");
    field.name = intern(in, "errno", 5);
    CHECK_EQ_STR(name_field(&e, &field), "sc_Xerrno");

    memset(&local_d, 0, sizeof local_d);
    local_d.name = intern(in, "int", 3);
    memset(&loc, 0, sizeof loc);
    loc.name = local_d.name;
    CHECK_EQ_STR(name_local(&e, &loc, 1), "sc_Xint");
    CHECK_EQ_STR(name_local(&e, &loc, 2), "sc_Xint_2");
    loc.name = 0;
    CHECK_EQ_STR(name_local(&e, &loc, 3), "tmp_3");
    CHECK_EQ_STR(name_block_label(&e, 7), "sc_bb7");

    /* helper and generic encoding */
    targs[0] = f.prim[P_I32];
    CHECK_EQ_STR(name_helper(&e, "div", targs, 1), "sc_H3divGP3i32E");
    CHECK_EQ_STR(name_type_component(&e, f.prim[P_I32]), "P3i32");
    CHECK_EQ_STR(name_type_component(&e, tyfix_adt(&f, f.point_decl, NULL, 0)),
                 "U5otherU5craftT5Point");
    memset(&cneg, 0, sizeof cneg);
    cneg.k = CONST_VAL;
    cneg.val = (uint64_t)(int64_t)-5;
    memset(&inst, 0, sizeof inst);
    inst.def = (Decl)&fn;
    inst.targs = targs;
    inst.ntargs = 1;
    cargs[0] = &cneg;
    inst.cargs = cargs;
    inst.ncargs = 1;
    CHECK_EQ_STR(name_inst(&e, &inst), "sc_U4mainU5craftF3intGP3i32Cn5E");

    tyfix_free(&f);
    arena_free(a);
}

static const char *fmt_cval(Cw *w, CtVal *v, const Type *ty) {
    return const_cval_init(w, v, ty);
}

static const char *cb_marker;
static bool cb_emit(Emit *e, const HirExpr *init, const Type *ty) {
    if ((const char *)init != cb_marker)
        return false;
    cw_printf(e->cw, CW_DATA, "(SC_MARK)");
    (void)ty;
    return true;
}

static void test_consts(void) {
    Arena *a = arena_new();
    TyFix f;
    Cw *w;
    LayoutModel lm;
    TargetCfg tc;
    Emit e;
    CtVal v;
    char *out;
    const char *s;
    TyFixDecl *m_d;
    const Type *m_ty, *sm_ty;
    TyFixDecl *sm_d;
    TyFixDecl *mode_d;
    const Type *mode_ty;
    HirDef en, var, en2;
    HirDef field2[2];
    HirDef *fv[2];
    CtVal elems[2], single;
    CtVal cval;
    HirDef kd;
    const char *nm;
    static HirExpr marker;

    tcfg_host(&tc);
    layout_model_from(&tc, &lm);
    tyfix_new(&f);
    w = cw_new(a, NULL, "main.craft", false);
    ctype_bind(w, f.tc, "main.craft");
    cw_set_model(w, &lm);
    memset(&e, 0, sizeof e);
    e.cw = w;
    e.tc = f.tc;

    memset(&v, 0, sizeof v);
    v.k = CV_INT;
    v.bits = 64;
    v.sgn = true;
    v.as.i = INT64_MIN;
    s = fmt_cval(w, &v, f.prim[P_I64]);
    CHECK_EQ_STR(s, "((int64_t)(-9223372036854775807 - 1))");

    v.bits = 64;
    v.sgn = false;
    v.as.u = 300;
    CHECK_EQ_STR(fmt_cval(w, &v, f.prim[P_U64]), "((uint64_t)300ull)");

    v.k = CV_BOOL;
    v.as.b = true;
    CHECK_EQ_STR(fmt_cval(w, &v, f.prim[P_BOOL]), "true");

    v.k = CV_CHAR;
    v.as.ch = 0x1F600u;
    CHECK_EQ_STR(fmt_cval(w, &v, f.prim[P_CHAR]), "((uint32_t)128512)");

    CHECK_EQ_STR(const_float_lit(w, 1.5, false), "0x1.8p+0");
    CHECK_EQ_STR(const_float_lit(w, 1.5, true), "0x1.8p+0f");
    CHECK_EQ_STR(const_float_lit(w, INFINITY, false), "SC_INF_F64");
    CHECK_EQ_STR(const_float_lit(w, -INFINITY, true), "(-SC_INF_F32)");
    CHECK_EQ_STR(const_float_lit(w, NAN, false), "SC_NAN_F64");
    CHECK_EQ_STR(const_float_lit(w, NAN, true), "SC_NAN_F32");

    memset(&v, 0, sizeof v);
    v.k = CV_STR;
    v.as.s.p = "hi";
    v.as.s.n = 2;
    s = fmt_cval(w, &v, f.str);
    has(s, "{ .ptr = (const char *)sc_H4data");
    has(s, ", .len = 2 }");
    out = render(w);
    has(out, "0x68, 0x69, 0x00");
    free(out);

    /* Q161 struct literal with designated initialisers */
    memset(elems, 0, sizeof elems);
    elems[0].k = CV_INT;
    elems[0].bits = 32;
    elems[0].sgn = true;
    elems[0].as.i = 1;
    elems[1] = elems[0];
    elems[1].as.i = 2;
    memset(&v, 0, sizeof v);
    v.k = CV_STRUCT;
    v.as.agg.v = elems;
    v.as.agg.n = 2;
    s = fmt_cval(w, &v, f.point);
    CHECK_EQ_STR(s, "{ .x = ((int32_t)1), .y = ((int32_t)2) }");

    /* Q200 plain enum with underlying type initialises as the literal cast */
    memset(&en, 0, sizeof en);
    en.kind = DK_ENUM;
    memset(field2, 0, sizeof field2);
    field2[0].kind = DK_VARIANT;
    field2[0].name = intern(f.names, "Idle", 4);
    field2[1].kind = DK_VARIANT;
    field2[1].name = intern(f.names, "Run", 3);
    field2[1].as.variant.has_disc = true;
    field2[1].as.variant.disc = 2;
    fv[0] = &field2[0];
    fv[1] = &field2[1];
    en.as.en.variants.v = fv;
    en.as.en.variants.n = 2;
    mode_d = tyfix_decl(&f, "Mode", ADF_ENUM);
    tyfix_variant(&f, mode_d, "Idle");
    tyfix_variant(&f, mode_d, "Run");
    tyfix_underlying(mode_d, f.prim[P_U8]);
    mode_ty = tyfix_adt(&f, mode_d, NULL, 0);
    memset(&single, 0, sizeof single);
    single.k = CV_ENUM;
    single.as.agg.def = &en;
    single.as.agg.variant = 1;
    s = fmt_cval(w, &single, mode_ty);
    CHECK_EQ_STR(s, "((uint8_t)2u)");
    (void)en2;

    /* Q155 interior mutability: Mutex itself and a struct containing it */
    m_d = tyfix_decl(&f, "Mutex", ADF_STRUCT);
    m_ty = tyfix_adt(&f, m_d, NULL, 0);
    CHECK(const_type_interior(w, m_ty));
    sm_d = tyfix_decl(&f, "HolderM", ADF_STRUCT);
    tyfix_field(&f, sm_d, "m", m_ty);
    sm_ty = tyfix_adt(&f, sm_d, NULL, 0);
    CHECK(const_type_interior(w, sm_ty));
    CHECK(!const_type_interior(w, f.prim[P_I32]));

    /* Q155 const/static qualification and naming */
    memset(&kd, 0, sizeof kd);
    kd.kind = DK_CONST;
    kd.name = intern(f.names, "K", 1);
    kd.ty = f.prim[P_I32];
    memset(&cval, 0, sizeof cval);
    cval.k = CV_INT;
    cval.bits = 32;
    cval.sgn = true;
    cval.as.i = 3;
    kd.as.cnst.cval = &cval;
    nm = const_static_decl(&e, &kd);
    CHECK_EQ_STR(nm, "sc_U4mainU5craftF1K");
    out = render(w);
    has(out, "static const int32_t sc_U4mainU5craftF1K = ((int32_t)3);");
    free(out);

    memset(&kd, 0, sizeof kd);
    kd.kind = DK_CONST;
    kd.name = intern(f.names, "MU", 2);
    kd.ty = m_ty;
    memset(&single, 0, sizeof single);
    single.k = CV_STRUCT;
    kd.as.cnst.cval = &single;
    nm = const_static_decl(&e, &kd);
    CHECK_EQ_STR(nm, "sc_U4mainU5craftF2MU");
    out = render(w);
    has(out, "static sc_U4mainU5craftT5Mutex sc_U4mainU5craftF2MU = { ._dummy = 0 };");
    CHECK(strstr(out, "static const sc_U4mainU5craftT5Mutex sc_U4mainU5craftF2MU") == NULL);
    free(out);

    memset(&var, 0, sizeof var);
    var.kind = DK_VAR;
    var.name = intern(f.names, "G", 1);
    var.ty = f.prim[P_I32];
    nm = const_static_decl(&e, &var);
    CHECK_EQ_STR(nm, "sc_U4mainU5craftF1G");
    out = render(w);
    has(out, "static int32_t sc_U4mainU5craftF1G;");
    free(out);

    /* registered constant-constructor callback is consulted first */
    lower_register_const_init(cb_emit);
    cb_marker = (const char *)&marker;
    memset(&kd, 0, sizeof kd);
    kd.kind = DK_CONST;
    kd.name = intern(f.names, "CC", 2);
    kd.ty = f.prim[P_I32];
    kd.as.cnst.init = &marker;
    kd.as.cnst.cval = &cval;
    nm = const_static_decl(&e, &kd);
    CHECK_EQ_STR(nm, "sc_U4mainU5craftF2CC");
    out = render(w);
    has(out, "static const int32_t sc_U4mainU5craftF2CC = (SC_MARK);");
    CHECK(strstr(out, "sc_U4mainU5craftF2CC = ((int32_t)3)") == NULL);
    free(out);

    tyfix_free(&f);
    arena_free(a);
}

int main(void) {
    test_names();
    test_consts();
    TEST_MAIN_END()
}
