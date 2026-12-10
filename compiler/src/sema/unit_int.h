#ifndef SC_SEMA_UNIT_INT_H
#define SC_SEMA_UNIT_INT_H

#include <stdio.h>

#include "sema/sema.h"

/* Private seam for the typed-HIR dump (B27-B29).  The public entry points live
   in sema.h; only the typed dump printer is declared here. */

/* Requirement 38: the typed core HIR dump printer, installed as
   SemaHooks.dump_hir by typeck_install. */
void hir_dump_typed(Sema *s, const HirUnit *u, FILE *out);

#endif
