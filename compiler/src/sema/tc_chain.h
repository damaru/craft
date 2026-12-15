#ifndef SC_SEMA_TC_CHAIN_H
#define SC_SEMA_TC_CHAIN_H

#include "sema/tc.h"

/* The typer's expansion-chain helpers (Q152, ISS-148).
 *
 * check_expr and tc_coerce publish the expansion stamp of the expression they
 * are checking in Tc.cur_hyg, and tc_err attaches the splice chain of that
 * stamp to the diagnostic it raises.  Two cases fall outside that window:
 *
 *   tc_unify     a unification reports its E300 through diag_add inside
 *                infer_unify, which holds only TyCtx and Diags and never the
 *                Tc that owns it, so it cannot name the chain itself.  Every
 *                typer call site unifies through this wrapper instead.
 *   tc_err_child the diagnostic is positioned on a child expression that has
 *                already returned from check_expr (so its stamp was restored)
 *                and names that child's own expansion stamp. */

/* What infer_unify returns: true when the types unified. */
bool tc_unify(Tc *tc, const Type *a, const Type *b, InferOrigin o);

/* tc_err under an explicit expansion stamp; `hyg` 0 falls back to cur_hyg. */
const Type *tc_err_child(Tc *tc, uint32_t hyg, Pos at, unsigned code,
                         const char *fmt, ...);

#endif
