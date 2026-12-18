/* Focused checks for M5e region constraint generation and `regions_run`:
 * USE/REF flow, universal return constraints, scope/task capture regions and
 * closure capture constraints. */

#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "check/check.h"
#include "check/cons.h"
#include "check/intrin_rules.h"
#include "check/regvars.h"
#include "check/region.h"
#include "sir/bits.h"
#include "sir/sir.h"

static SirTy slot_ty(Hb *f, const char *name, SirTyKind kind,
                     const uint8_t *vars, uint32_t n) {
    SirTy t = HB_ty_named(f, kind, name);
    SirSlot *slots = n ? (SirSlot *)arena_alloc(f->a, (size_t)n * sizeof *slots)
                       : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        slots[i] = HB_slot((uint8_t)SRK_ELIDED, vars ? vars[i] : (uint8_t)SV_CO, 0);
    HB_set_slots(f, t, slots, n, NULL);
    return t;
}

static bool has_cons(const RegionCx *rcx, RVar longer, RVar shorter,
                     RegReason reason) {
    size_t i;

    for (i = 0; i < rcx->cons.n; i++) {
        const Outlives *c = &rcx->cons.v[i];

        if (c->longer == longer && c->shorter == shorter &&
            c->reason == (uint8_t)reason)
            return true;
    }
    return false;
}

static void test_regions_use_ref_flow(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, s, out;
    SirBlock b0;
    SirLoan l0;
    CheckCx cx;
    RegionCx rcx;
    LoanFlow lf;
    RVar rv, sv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "flow");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    s = HB_local(&f, body, ref_ty, "s", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false,
                 HB_place(&f, body, a));
    /* P0: r = &a; P1: out = a; P2: s = r; P3: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, a)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, s),
                                   HB_rv_use(&f, ref_ty, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&cx, body, &rcx, &lf), 0);
    rv = regions_slot_var(&rcx, r, 0);
    sv = regions_slot_var(&rcx, s, 0);
    CHECK(rv != SIR_NONE && sv != SIR_NONE);
    /* r is live before P1 and P2.  A covariant USE from r to s requires
     * region(r) to contain region(s) (src: dst), so the recorded constraint
     * is rv: sv; s itself is never used and stays empty. */
    CHECK(bits_test(&rcx.val[rv], 1));
    CHECK(bits_test(&rcx.val[rv], 2));
    CHECK(!bits_test(&rcx.val[rv], 0));
    CHECK(!bits_test(&rcx.val[sv], 1));
    CHECK(!bits_test(&rcx.val[sv], 2));
    CHECK(has_cons(&rcx, rv, sv, RS_ASSIGN));
    CHECK_EQ_INT(body->loans[l0].reserve, 0);
    CHECK_EQ_INT(body->loans[l0].activate, 0);
    CHECK(loan_in_scope(&rcx, &lf, l0, 2));
    HB_free(&f);
}

static void test_regions_return_universal(void) {
    Hb f;
    SirBody *body;
    SirSig *sig;
    SirTy ref_ty;
    SirLocal ret, a;
    SirBlock b0;
    SirLoan l0;
    CheckCx cx;
    RegionCx rcx;
    LoanFlow lf;
    Sym names[1];
    SigSlot rslots[1];
    RVar svar;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "retb");
    ret = HB_local(&f, body, ref_ty, "<ret>", LF_RET);
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    names[0] = HB_sym(&f, "a");
    rslots[0].kind = SG_LIFE;
    rslots[0].var = 0;
    rslots[0].idx = 0;
    sig = HB_sig(&f, ref_ty);
    sig->nlife = 1;
    sig->life_name = names;
    sig->rslots.n = 1;
    sig->rslots.s = rslots;
    body->sig = sig;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false,
                 HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, ret),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&cx, body, &rcx, &lf), 0);
    CHECK_EQ_INT(rcx.nuniv, 1);
    svar = regions_slot_var(&rcx, ret, 0);
    CHECK(svar != SIR_NONE);
    /* The return slot's region must outlive the universal result lifetime
     * (src: dst, here svar: 1). */
    CHECK(has_cons(&rcx, svar, 1, RS_RETURN));
    HB_free(&f);
}

static void test_regions_scope_task(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal tok, child, cap, task;
    SirBlock b0, b1, b2, b3;
    SirOperand args[3], barr[1];
    CheckCx cx;
    RegionCx rcx;
    LoanFlow lf;
    RVar sv, cv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "scope");
    tok = HB_local(&f, body, f.t_i32, "tok", LF_TEMP);
    child = HB_local(&f, body, f.t_i32, "child", LF_VAR);
    cap = HB_local(&f, body, ref_ty, "cap", LF_VAR);
    task = HB_local(&f, body, f.t_i32, "task", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    b3 = HB_block(body);
    body->entry = b0;
    HB_term(body, b0, HB_intrin_call0(&f, IN_SCOPE_ENTER,
                                      HB_place(&f, body, tok), b1));
    args[0] = HB_op_copy(&f, body, tok);
    args[1] = HB_op_copy(&f, body, child);
    args[2] = HB_op_copy(&f, body, cap);
    HB_term(body, b1, HB_intrin_call(&f, IN_TASK_START, args, 3,
                                     HB_place(&f, body, task), b2, NULL, 0));
    barr[0] = HB_op_copy(&f, body, tok);
    HB_term(body, b2, HB_intrin_call(&f, IN_SCOPE_BARRIER, barr, 1,
                                     HB_no_place(), b3, NULL, 0));
    HB_term(body, b3, HB_return(&f));
    HB_finish(body);

    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&cx, body, &rcx, &lf), 0);
    sv = regions_scope_var(&rcx, b0);
    cv = regions_slot_var(&rcx, cap, 0);
    CHECK(sv != SIR_NONE && cv != SIR_NONE);
    /* The scope region covers the task/barrier blocks and stops after the
     * barrier; the capture loan region contains it. */
    CHECK(bits_test(&rcx.val[sv], body->blocks[b1].first));
    CHECK(bits_test(&rcx.val[sv], body->blocks[b2].first));
    CHECK(!bits_test(&rcx.val[sv], body->blocks[b3].first));
    CHECK(has_cons(&rcx, cv, sv, RS_CAPTURE));
    CHECK(bits_test(&rcx.val[cv], body->blocks[b1].first));
    HB_free(&f);
}

static void test_regions_closure_capture(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty, fn_ty, clo_ty;
    SirSlot outer[1];
    SirLocal cap, clo;
    SirBlock b0;
    SirPlace dest;
    SirRvalue rv;
    SirOperand op;
    CheckCx cx;
    RegionCx rcx;
    LoanFlow lf;
    RVar cv, ov;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    fn_ty = slot_ty(&f, "fn", STK_FN, NULL, 0);
    clo_ty = slot_ty(&f, "closure", STK_CLOSURE_REF, NULL, 1);
    outer[0] = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);
    HB_set_slots(&f, clo_ty, outer, 1, NULL);
    body = HB_body(&f, "clos");
    cap = HB_local(&f, body, ref_ty, "cap", LF_VAR);
    clo = HB_local(&f, body, clo_ty, "clo", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    memset(&op, 0, sizeof op);
    op.kind = SO_COPY;
    op.place = HB_place(&f, body, cap);
    op.ty = ref_ty;
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_CLOSURE;
    rv.ty = clo_ty;
    rv.n = 1;
    rv.ops = &op;
    rv.closure = 0;
    dest = HB_place(&f, body, clo);
    HB_stmt(body, b0, HB_st_assign(&f, dest, rv, 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&cx, body, &rcx, &lf), 0);
    cv = regions_slot_var(&rcx, cap, 0);
    ov = regions_slot_var(&rcx, clo, 0);
    CHECK(cv != SIR_NONE && ov != SIR_NONE);
    CHECK(has_cons(&rcx, cv, ov, RS_CAPTURE));
    (void)fn_ty;
    HB_free(&f);
}

int main(void) {
    test_regions_use_ref_flow();
    test_regions_return_universal();
    test_regions_scope_task();
    test_regions_closure_capture();
    TEST_MAIN_END();
}
