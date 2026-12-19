#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lower/emit_int.h"
#include "sir/sir.h"
#include "sir/intrin.h"
#include "tyfix.h"

/* ---- stubs for the sibling c15/c34/c35 modules absent in a unit build ---- */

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
    snprintf(b, sizeof b, "%s_%u",
             (e->body && idx >= 1 && idx <= e->body->nargs) ? "p" : "l", idx);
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

int main(void) {
    TyFix f;
    Arena *a;
    Cw *w;
    Emit e;
    LowerOpts o;
    SirBody *b;
    Sym sn;
    SirBlock blk, dead;
    SirStmt st;
    SirTerm tm;
    SirOperand op;
    SirPlace p0, p3;
    char *out;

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

    sn = intern(f.names, "add", 3);
    b = sir_body_new(a, sn, SIR_NONE, (Pos){ 0, 0 }, NULL);
    (void)sir_new_local(b, f.prim[P_I32], 0, LF_RET, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.prim[P_I32], intern(f.names, "a", 1), LF_ARG, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.prim[P_I32], intern(f.names, "b", 1), LF_ARG, (Pos){ 0, 0 });
    (void)sir_new_local(b, f.prim[P_I32], intern(f.names, "x", 1), LF_VAR, (Pos){ 0, 0 });
    b->nargs = 2;

    blk = sir_new_block(b);
    dead = sir_new_block(b);
    /* _0 = x (reads _3; _1, _2 and _0 are unread) */
    p0 = sir_place_local(b, 0);
    p3 = sir_place_local(b, 3);
    memset(&op, 0, sizeof op);
    op.kind = SO_COPY;
    op.place = p3;
    op.ty = f.prim[P_I32];
    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.u.assign.dst = p0;
    st.u.assign.rv.kind = RV_USE;
    st.u.assign.rv.ty = f.prim[P_I32];
    st.u.assign.rv.n = 1;
    st.u.assign.rv.ops = &op;
    sir_push_stmt(b, blk, st);
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_RETURN;
    sir_set_term(b, blk, tm);
    /* A switch that targets the second block: label analysis must see it. */
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_SWITCH;
    tm.u.sw.discr.kind = SO_CONST;
    tm.u.sw.discr.ty = f.prim[P_BOOL];
    tm.u.sw.ncase = 1;
    {
        static SirCase c = { 0, 0 };

        c.target = blk;
        tm.u.sw.cases = &c;
        tm.u.sw.otherwise = blk;
    }
    sir_set_term(b, dead, tm);

    emit_fn_proto(&e, NULL, b, "add", true);
    emit_fn_begin(&e, b, NULL, "add", true);
    emit_fn_end(&e);
    out = render(w);

    CHECK(strstr(out, "static int32_t add(int32_t p_1, int32_t p_2);\n") != NULL);
    CHECK(strstr(out, "static int32_t add(int32_t p_1, int32_t p_2)\n{\n") != NULL);
    CHECK(strstr(out, "int32_t l_0 = {0};\n") != NULL);
    CHECK(strstr(out, "int32_t l_3 = {0};\n") != NULL);
    CHECK(strstr(out, "(void)p_1;\n") != NULL);
    CHECK(strstr(out, "(void)p_2;\n") != NULL);
    CHECK(strstr(out, "(void)l_0;\n") != NULL);
    CHECK(strstr(out, "(void)l_3;\n") == NULL);
    CHECK(strstr(out, "}\n") != NULL);
    free(out);

    /* Analysis API: x (_3) is read, _0/_1/_2 are not; block 1 is targeted. */
    CHECK(emit_fn_local_used(&e, 3) == false);   /* cleared by emit_fn_end */
    emit_fn_analyze(&e, b);
    CHECK(emit_fn_local_used(&e, 3) == true);
    CHECK(emit_fn_local_used(&e, 0) == false);
    CHECK(emit_fn_local_used(&e, 1) == false);
    CHECK(emit_fn_label_used(&e, blk) == true);
    CHECK(emit_fn_label_used(&e, dead) == false); /* no terminator targets dead */

    /* A function that calls setjmp: every local becomes volatile. */
    {
        SirBody *b2 = sir_body_new(a, sn, SIR_NONE, (Pos){ 0, 0 }, NULL);
        SirBlock b0;
        SirTerm t;

        (void)sir_new_local(b2, f.prim[P_C_INT], 0, LF_RET, (Pos){ 0, 0 });
        (void)sir_new_local(b2, f.prim[P_I32], intern(f.names, "v", 1), LF_VAR,
                            (Pos){ 0, 0 });
        b2->nargs = 0;
        b0 = sir_new_block(b2);
        memset(&t, 0, sizeof t);
        t.kind = TM_CALL;
        t.u.call.callee.kind = CL_INTRINSIC;
        t.u.call.callee.intrinsic = IN_SETJMP;
        t.u.call.nargs = 0;
        t.u.call.dest = sir_place_local(b2, 0);
        t.u.call.target = SIR_NONE;
        sir_set_term(b2, b0, t);

        w = cw_new(a, NULL, "t2.sc", false);
        ctype_bind(w, f.tc, "t2.sc");
        cw_set_tyctx(w, f.tc);
        e.cw = w;
        emit_fn_begin(&e, b2, NULL, "sj", true);
        emit_fn_end(&e);
        out = render(w);
        CHECK(strstr(out, "volatile int32_t l_1 = {0};\n") != NULL);
        CHECK(strstr(out, "volatile int l_0 = {0};\n") != NULL);
        free(out);
    }

    tyfix_free(&f);
    arena_free(a);
    TEST_MAIN_END();
}
