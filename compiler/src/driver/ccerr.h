#ifndef SC_DRIVER_CCERR_H
#define SC_DRIVER_CCERR_H

#include "base.h"
#include "base/diag.h"
#include "lower/cwriter.h"

/* Classify one C compiler diagnostic text. A named sc_layout_chk_N is looked
   up in CHECKS: LC_WIDTH resolves to E405 and a layout-model value (size,
   align, offset) resolves to E408. Any other rejection is E405. `*check_id`
   receives N when a known check was named, or UINT32_MAX otherwise. */
unsigned ccerr_classify(const char *text, const LayoutChk *checks,
                        size_t nchecks, unsigned *check_id);

/* Report the classified failure through D (E405 or E408). TARGET names the
   target configuration, C_FILE the rejected C file, and the compiler text is
   attached as a note. Returns the diagnostic code added (405 or 408), or 0
   when D is NULL. */
int ccerr_report(Diags *d, const char *text, const char *target,
                 const LayoutChk *checks, size_t nchecks, const char *c_file);

#endif
