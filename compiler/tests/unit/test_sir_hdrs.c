/* Compile and linkage test for the M5 header set.
 *
 * Every M5 header is included in one translation unit together with the
 * headers of M1-M4 whose names share the namespace: M1's tok.h/ast.h
 * (TK_*, NK_*, Origin), M2's hir.h (DK_*, HX_*), M3's types.h/infer.h/
 * hir_core.h (TyKind, RegionKind, TY_*, RG_*, ConstKind, InferOrigin) and
 * M4's reqs.h (RQ_* flags).  The checks below only touch names that could
 * collide or that the M5 interfaces alias; if any two headers disagree on a
 * typedef or enum spelling, this test fails to compile. */

#include "harness.h"
#include "base.h"
#include "arena.h"
#include "diag.h"
#include "intern.h"
#include "srcmap.h"

/* M1 */
#include "syntax/tok.h"
#include "syntax/ast.h"

/* M2 */
#include "sema/hir.h"

/* M3 */
#include "sema/types.h"
#include "sema/infer.h"
#include "sema/hir_core.h"

/* M4 */
#include "sema/reqs.h"

/* M5 (src/sir and src/check), every public header. */
#include "sir/sir.h"
#include "sir/bits.h"
#include "sir/tyview.h"
#include "sir/intrin.h"
#include "sir/sirbuild.h"
#include "sir/build_capture.h"
#include "check/own.h"
#include "check/region.h"
#include "check/sig.h"
#include "check/facts.h"
#include "check/check.h"

int main(void) {
    /* The aliases the M5 interfaces rely on resolve to the earlier
       milestones' types. */
    const Type *ty = NULL;
    SirTy sty = ty;
    HirId hid = 0;
    NodeId nid = hid;
    HirItem *item = NULL;
    HirDef *def = item;
    const SirConst cv = NULL;
    const TyView *tv = NULL;

    (void)sty;
    (void)nid;
    (void)def;
    (void)cv;
    (void)tv;

    /* Names from M1-M4 that the M5 headers sit beside. */
    CHECK(TK_EOF == 0);
    CHECK(NK_FILE != NK_BOOL);
    CHECK(DK_FN != DK_LOCAL);
    CHECK(HX_BOOL != HX_CALL);
    CHECK((int)HK_BORROW_CORE > (int)HK_M3_BASE);
    CHECK(BO_USER != BO_RECV);
    CHECK(RQ_USER_WRITTEN != 0);
    CHECK(TY_REF != TY_MUT);
    CHECK(RG_STATIC != RG_ELIDED);
    CHECK(CONST_VAL != CONST_PARAM);
    CHECK(RQ_COMPILER_ONLY != RQ_UNSAFE_OK);

    /* M5 enums, flags and structs are all visible together. */
    CHECK_EQ_INT(SIR_NONE, 0xFFFFFFFFu);
    CHECK(SIR_NONE > 0);
    CHECK(STK_INT != STK_HELD);
    CHECK(SV_CO != SV_INV);
    CHECK(SRK_STATIC != SRK_PARAM);
    CHECK(SRQ_COPY != SRQ_ZEROABLE);
    CHECK(IF_DIVERGES != IF_UNSAFE);
    CHECK(IN_FREE < IN_COUNT);
    CHECK(PJ_FIELD != PJ_DOWNCAST);
    CHECK(PB_LOCAL != PB_GLOBAL);
    CHECK(SO_COPY != SO_CONST);
    CHECK(SOF_DESTRUCT != SOF_REBORROW);
    CHECK(SB_SHARED != SB_MUT_2PHASE);
    CHECK(SCK_NUMERIC != SCK_OTHER);
    CHECK(SAG_STRUCT != SAG_VARIANT);
    CHECK(RV_USE != RV_CLOSURE);
    CHECK(ST_ASSIGN != ST_UNSAFE_END);
    CHECK(DROP_SCOPE != DROP_UNBOUND);
    CHECK(TM_GOTO != TM_TRAP);
    CHECK(SW_IF != SW_OTHER);
    CHECK(CL_FN != CL_INTRINSIC);
    CHECK(LF_ARG != LF_UPVAR);
    CHECK(LV_USER != LV_TEMP_BORROW);
    CHECK(BODY_UNSAFE_FN != BODY_CLOSURE);
    CHECK(BF_LOOP_HEADER != BF_INSERTED);
    CHECK(SF_UNSAFE != 0);
    CHECK(OS_NONE != OS_MOVED);
    CHECK(RS_ASSIGN != RS_BOUND);
    CHECK(FEV_MUT_LOAN != FEV_UNSAFE_EXIT);
    CHECK(BS_BLOCK != BS_DEFER_COPY);
    CHECK(BX_FALL != BX_GOTO);
    CHECK(BA_VALUE != BA_EXCL);
    CHECK(BLD_CLOSURE_PLAIN != BLD_CLOSURE_GC);

    /* Key records of each M5 header instantiate without collisions. */
    {
        SirOrigin org;
        SirPlace place;
        SirProj proj;
        SirOperand op;
        SirRvalue rv;
        SirStmt st;
        SirTerm term;
        SirBody body;
        SirLocalDecl ldecl;
        SirLoanInfo loan;
        SirGlobal glob;
        SirUnit unit;
        SirSlot slot;
        Bits bits;
        SirSig sig;
        SigSlots sslots;
        SigBound bound;
        RegionCx rcx;
        LoanFlow lf;
        Outlives out;
        OwnInfo own;
        OwnState os = OS_OWNED;
        FactEvent ev;
        CheckOpts opts;
        CheckCx cx;
        BldScope scope;
        Bld bld;
        SirBlockData blk;
        SirCase cs;
        SirCallee cal;

        memset(&org, 0, sizeof org);
        memset(&place, 0, sizeof place);
        memset(&proj, 0, sizeof proj);
        memset(&op, 0, sizeof op);
        memset(&rv, 0, sizeof rv);
        memset(&st, 0, sizeof st);
        memset(&term, 0, sizeof term);
        memset(&body, 0, sizeof body);
        memset(&ldecl, 0, sizeof ldecl);
        memset(&loan, 0, sizeof loan);
        memset(&glob, 0, sizeof glob);
        memset(&unit, 0, sizeof unit);
        memset(&slot, 0, sizeof slot);
        memset(&bits, 0, sizeof bits);
        memset(&sig, 0, sizeof sig);
        memset(&sslots, 0, sizeof sslots);
        memset(&bound, 0, sizeof bound);
        memset(&rcx, 0, sizeof rcx);
        memset(&lf, 0, sizeof lf);
        memset(&out, 0, sizeof out);
        memset(&own, 0, sizeof own);
        memset(&ev, 0, sizeof ev);
        memset(&opts, 0, sizeof opts);
        memset(&cx, 0, sizeof cx);
        memset(&scope, 0, sizeof scope);
        memset(&bld, 0, sizeof bld);
        memset(&blk, 0, sizeof blk);
        memset(&cs, 0, sizeof cs);
        memset(&cal, 0, sizeof cal);

        CHECK_EQ_INT(org.defer, 0);
        CHECK_EQ_INT(own_join(os, OS_FREED), OS_MOVED);
        CHECK(!opts.dump_sir && !cx.opt.dump_facts);
        CHECK_EQ_INT(bld.cur, 0);
        CHECK_EQ_INT(scope.kind, BS_BLOCK);
        CHECK_EQ_INT(cal.kind, CL_FN);
        CHECK_EQ_INT(ev.kind, FEV_MUT_LOAN);
        CHECK_EQ_INT(rcx.nvars, 0);
        CHECK_EQ_INT(sig.nparam, 0);
        CHECK_EQ_INT(slot.kind, SRK_STATIC);
        CHECK_EQ_INT(bound.longer, 0);
        CHECK_EQ_INT(sslots.n, 0);
        CHECK_EQ_INT(out.reason, RS_ASSIGN);
        CHECK_EQ_INT(unit.nbodies, 0);
        CHECK_EQ_INT(loan.two_phase, 0);
        CHECK_EQ_INT(cs.value, 0);
        CHECK_EQ_INT(blk.nstmt, 0);
        CHECK_EQ_INT(place.base, PB_LOCAL);
        CHECK_EQ_INT(proj.kind, PJ_FIELD);
        CHECK_EQ_INT(rv.kind, RV_USE);
        CHECK_EQ_INT(st.kind, ST_ASSIGN);
        CHECK_EQ_INT(term.kind, TM_GOTO);
        CHECK_EQ_INT(body.entry, 0);
        CHECK_EQ_INT(ldecl.flags, 0);
        CHECK_EQ_INT(glob.is_var, 0);
        CHECK_EQ_INT(bits.n, 0);
        CHECK_EQ_INT(lf.in_scope_entry, 0);
    }

    /* The intrinsic table's X-macro rows are visible through IntrinId. */
    CHECK_EQ_STR(intrin_name(IN_TASK_START), "task_start");
    CHECK_EQ_INT(intrin_by_name("task_start"), IN_TASK_START);
    CHECK_EQ_INT(intrin_by_name("no.such.intrinsic"), IN_COUNT);
    CHECK((intrin_flags(IN_TASK_START) & IF_CAPTURES) != 0);
    (void)hid;

    TEST_MAIN_END()
}
