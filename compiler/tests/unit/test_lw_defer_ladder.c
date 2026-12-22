#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lower/emit.h"
#include "lower/emit_int.h"
#include "lower/lower.h"
#include "sema/hir.h"
#include "sema/tcfg.h"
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

static uint32_t count_substr(const char *hay, const char *needle) {
    uint32_t n = 0;
    size_t nlen = strlen(needle);
    const char *p = hay;

    while ((p = strstr(p, needle)) != NULL) {
        n++;
        p += nlen;
    }
    return n;
}

static SirStmt mk_defer_assign(SirBody *b, SirLocal dst, SirLocal src,
                               const Type *ty, uint32_t copy_id,
                               HirId hir, uint32_t off) {
    SirStmt st;
    SirOperand *op = arena_alloc(b->arena, sizeof *op);

    memset(op, 0, sizeof *op);
    op->kind = SO_COPY;
    op->ty = ty;
    op->place = sir_place_local(b, src);

    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org.defer = copy_id;
    st.org.hir = hir;
    st.org.pos = (Pos){ 1, off };
    st.u.assign.dst = sir_place_local(b, dst);
    st.u.assign.rv.kind = RV_USE;
    st.u.assign.rv.ty = ty;
    st.u.assign.rv.n = 1;
    st.u.assign.rv.ops = op;
    return st;
}

int main(void) {
    TyFix f;
    Arena *a;
    Module mod;
    HirUnit hu;
    HirDef fn;
    HirDef *items[1];
    HirBlock dummy;
    SirBody *body;
    SirBlock b0, b1, b2, b3;
    SirLocal lx, ly, s1, s2;
    SirTerm tm;
    SirCase cs[2];
    SirUnit su;
    SirBody *bodies[1];
    LowerOpts o;
    LowerOut lo_out;
    TargetCfg cfg;
    CheckCx cx;
    const Type *i32;
    char *out;

    tyfix_new(&f);
    a = arena_new();
    i32 = f.prim[P_I32];

    memset(&mod, 0, sizeof mod);
    mod.rel = "ladder.craft";
    memset(&hu, 0, sizeof hu);
    hu.mod = &mod;
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f.names, "setup", 5);
    fn.flags = DF_PUB;
    fn.unit = &hu;
    fn.as.fn.body = &dummy;
    items[0] = &fn;
    hu.items.v = items;
    hu.items.n = 1;

    body = sir_body_new(a, fn.name, SIR_NONE, (Pos){ 0, 0 }, NULL);
    (void)sir_new_local(body, i32, 0, LF_RET, (Pos){ 0, 0 });
    lx = sir_new_local(body, i32, intern(f.names, "x", 1), LF_VAR, (Pos){ 0, 0 });
    ly = sir_new_local(body, i32, intern(f.names, "y", 1), LF_VAR, (Pos){ 0, 0 });
    s1 = sir_new_local(body, i32, intern(f.names, "src_a", 5), LF_VAR, (Pos){ 0, 0 });
    s2 = sir_new_local(body, i32, intern(f.names, "src_b", 5), LF_VAR, (Pos){ 0, 0 });
    body->nargs = 0;

    b0 = sir_new_block(body);
    b1 = sir_new_block(body);
    b2 = sir_new_block(body);
    b3 = sir_new_block(body);

    memset(&tm, 0, sizeof tm);
    tm.kind = TM_SWITCH;
    tm.u.sw.discr.kind = SO_COPY;
    tm.u.sw.discr.place = sir_place_local(body, lx);
    tm.u.sw.discr.ty = i32;
    cs[0].value = 1;
    cs[0].target = b1;
    cs[1].value = 2;
    cs[1].target = b2;
    tm.u.sw.ncase = 2;
    tm.u.sw.cases = cs;
    tm.u.sw.otherwise = b3;
    sir_set_term(body, b0, tm);

    /* b1: [D2, D1] + return (canonical owner ladder) */
    sir_push_stmt(body, b1, mk_defer_assign(body, lx, s2, i32, 0, 102, 20));
    sir_push_stmt(body, b1, mk_defer_assign(body, ly, s1, i32, 0, 101, 10));
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_RETURN;
    sir_set_term(body, b1, tm);

    /* b2: [D2, D1] + return (shares full ladder at D2) */
    sir_push_stmt(body, b2, mk_defer_assign(body, lx, s2, i32, 1, 102, 20));
    sir_push_stmt(body, b2, mk_defer_assign(body, ly, s1, i32, 1, 101, 10));
    sir_set_term(body, b2, tm);

    /* b3: [D1] + return (shares tail suffix at D1) */
    sir_push_stmt(body, b3, mk_defer_assign(body, ly, s1, i32, 2, 101, 10));
    sir_set_term(body, b3, tm);

    bodies[0] = body;
    memset(&su, 0, sizeof su);
    su.unit = &hu;
    su.bodies = bodies;
    su.nbodies = 1;

    tcfg_host(&cfg);
    memset(&cx, 0, sizeof cx);
    cx.tc = f.tc;
    memset(&o, 0, sizeof o);
    o.cfg = &cfg;
    o.line_directives = false;
    o.bounds_checks = true;
    o.display_path = "ladder.craft";
    o.chk = &cx;
    memset(&lo_out, 0, sizeof lo_out);

    CHECK(emit_unit_lower(&o, &su, a, f.diags, &lo_out) == 0);
    CHECK(lo_out.cw != NULL);
    out = render(lo_out.cw);

    /* D2 and D1 are each emitted exactly once instead of 2x and 3x. */
    CHECK(count_substr(out, "x = src_b;") == 1);
    CHECK(count_substr(out, "y = src_a;") == 1);
    CHECK(count_substr(out, "sc_defer_lbl_1: ;") == 1);
    CHECK(count_substr(out, "sc_defer_lbl_2: ;") == 1);
    CHECK(count_substr(out, "goto sc_defer_lbl_1;") == 1);
    CHECK(count_substr(out, "goto sc_defer_lbl_2;") == 1);

    free(out);
    arena_free(a);
    tyfix_free(&f);
    TEST_MAIN_END();
}
