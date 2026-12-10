#ifndef SC_SEMA_UNIT_INT_H
#define SC_SEMA_UNIT_INT_H

#include <stdio.h>

#include "sema/sema.h"
#include "sema/tc.h"

/* Private seam between unit.c, body.c and hir_tydump.c (B27-B29).  The public
   entry points stay in typer.h; only the Typed HIR dump and the TyCtx lookup
   used by sema_check_unit live here. */

/* The Tc created for a Sema by tc_for_sema, found from the TyCtx passed to
   sema_check_unit.  NULL when no typeck plugin was installed for that TyCtx. */
struct Tc *tc_for_tyctx(TyCtx *tctx);

/* Requirement 38: the typed core HIR dump printer.  SemaHooks has no printer
   field yet (that is B02's cross-milestone edit); the symbol is exported so
   the driver row can install it. */
void hir_dump_typed(Sema *s, const HirUnit *u, FILE *out);

#endif
