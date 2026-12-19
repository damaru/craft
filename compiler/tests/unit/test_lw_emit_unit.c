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

/* Stubs for the M6c2 and c40 symbols the emitter module references but the
   minimal body used here never needs. */
void emit_drop(Emit *e, Type *t, const char *place) {
    (void)e;
    (void)t;
    (void)place;
}
bool emit_rv_closure(Emit *e, const SirPlace *d, const SirRvalue *rv) {
    (void)e;
    (void)d;
    (void)rv;
    return false;
}
bool emit_rv_other(Emit *e, const SirPlace *d, const SirRvalue *rv) {
    (void)e;
    (void)d;
    (void)rv;
    return false;
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static void run_case(TyFix *f, Arena *a, int fp_mode, char **main_out,
                     char **strict_out, LowerOut *lo_out) {
    Module mod;
    HirUnit hu;
    HirDef fn;
    HirDef *items[1];
    HirBlock dummy;
    SirBody *body;
    SirBlock blk;
    SirTerm term;
    SirUnit su;
    SirBody *bodies[1];
    LowerOpts o;
    TargetCfg cfg;
    CheckCx cx;

    memset(&mod, 0, sizeof mod);
    mod.rel = "t.sc";
    memset(&hu, 0, sizeof hu);
    hu.mod = &mod;
    hu.fp_mode = fp_mode;
    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;
    fn.name = intern(f->names, "f", 1);
    fn.flags = DF_PUB;
    fn.unit = &hu;
    fn.pos = (Pos){ 0, 0 };
    fn.as.fn.body = &dummy;
    items[0] = &fn;
    hu.items.v = items;
    hu.items.n = 1;

    body = sir_body_new(a, fn.name, SIR_NONE, fn.pos, NULL);
    (void)sir_new_local(body, f->prim[P_I32], 0, LF_RET, (Pos){ 0, 0 });
    body->nargs = 0;
    blk = sir_new_block(body);
    memset(&term, 0, sizeof term);
    term.kind = TM_RETURN;
    sir_set_term(body, blk, term);
    bodies[0] = body;
    memset(&su, 0, sizeof su);
    su.unit = &hu;
    su.bodies = bodies;
    su.nbodies = 1;

    tcfg_host(&cfg);
    memset(&cx, 0, sizeof cx);
    cx.tc = f->tc;
    memset(&o, 0, sizeof o);
    o.cfg = &cfg;
    o.line_directives = false;
    o.bounds_checks = true;
    o.display_path = "t.sc";
    o.chk = &cx;
    memset(lo_out, 0, sizeof *lo_out);
    CHECK(emit_unit_lower(&o, &su, a, f->diags, lo_out) == 0);
    CHECK(lo_out->cw != NULL);
    *main_out = render(lo_out->cw);
    *strict_out = lo_out->strict_cw ? render(lo_out->strict_cw) : NULL;
}

int main(void) {
    TyFix f;
    Arena *a;
    char *m1 = NULL, *s1 = NULL;
    char *m2 = NULL, *s2 = NULL;
    LowerOut lo1, lo2;

    tyfix_new(&f);
    a = arena_new();
    run_case(&f, a, FPM_STRICT, &m1, &s1, &lo1);
    CHECK(s1 == NULL);
    CHECK(lo1.strict_cw == NULL);
    CHECK(strncmp(m1, "#pragma STDC FP_CONTRACT OFF\n", strlen("#pragma STDC FP_CONTRACT OFF\n")) == 0);
    CHECK(strstr(m1, "sc_U1tU2scF1f") != NULL);
    CHECK(lo1.nexports == 1);
    CHECK(lo1.exports != NULL && strcmp(lo1.exports[0].name, "sc_U1tU2scF1f") == 0);
    CHECK(lo1.exports != NULL && lo1.exports[0].pub);

    run_case(&f, a, FPM_CONTRACT, &m2, &s2, &lo2);
    CHECK(s2 != NULL);
    CHECK(lo2.strict_cw != NULL);
    CHECK(strncmp(m2, "#pragma STDC FP_CONTRACT ON\n", strlen("#pragma STDC FP_CONTRACT ON\n")) == 0);
    CHECK(strncmp(s2, "#pragma STDC FP_CONTRACT OFF\n", strlen("#pragma STDC FP_CONTRACT OFF\n")) == 0);

    free(m1);
    free(s1);
    free(m2);
    free(s2);
    tyfix_free(&f);
    arena_free(a);
    TEST_MAIN_END();
}
