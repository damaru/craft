#include "sema/closure.h"
#include "sema/pat_int.h"
#include "sema/tc.h"

/* M3c dispatch registration.  The expression kinds routed by check_expr.c's
   static table (including HX_MATCH) are deliberately absent: the static table
   wins, so a duplicate row here would be dead.  Only the kinds no static table
   covers are listed. */

/* C14 builtin_ty.c.  closure.h declares the builtin group entry; the two
   language forms have no separate header. */
const Type *check_sizeof(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_alignof(Tc *tc, HirExpr *e, const Expect *ex);

/* HS_MATCH carries its match expression in st->e (hir_build_stmt.c).  The
   statement form yields void, so the arms are checked against a void
   expectation rather than the value expectation check_expr would pass. */
static const Type *check_match_stmt(Tc *tc, HirStmt *st, const Expect *ex) {
    Expect vx;
    const Type *vt;

    (void)ex;
    if (!tc || !st)
        return NULL;
    vt = tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
    if (st->e) {
        vx.ty = vt;
        vx.cx = CX_VALUE;
        (void)check_match(tc, st->e, &vx);
    }
    return vt;
}

const TcRow tc_rows_c[] = {
    { TC_SLOT_LET_PAT, TC_SLOT, { .let_pat = check_let_pat } },
    { HX_CLOSURE, TC_EXPR, { .expr = check_closure } },
    { HS_MATCH, TC_STMT, { .stmt = check_match_stmt } },
    { HX_SIZEOF, TC_EXPR, { .expr = check_sizeof } },
    { HX_ALIGNOF, TC_EXPR, { .expr = check_alignof } },
    { 0, TC_EXPR, { .expr = 0 } }
};
