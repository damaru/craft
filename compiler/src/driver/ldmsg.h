#ifndef SC_DRIVER_LDMSG_H
#define SC_DRIVER_LDMSG_H

#include "base.h"
#include "base/diag.h"

/* Kinds of linker failure mapped to E406. */
typedef enum LdMsgKind {
    LDMSG_OTHER = 0,
    LDMSG_PLATFORM_HOOK,      /* undefined sc_platform_trap/abort/entropy */
    LDMSG_ABI,                /* binding ABI marker missing or mismatched */
    LDMSG_DUPLICATE,          /* duplicate definition of one symbol */
    LDMSG_UNRESOLVED          /* any other unresolved symbol */
} LdMsgKind;

/* Classify linker text and name the offending symbol or hook when one can be
   extracted. `*symbol` is set to an allocated string when non-NULL, or NULL. */
LdMsgKind ldmsg_classify(const char *text, char **symbol);

/* Report linker text as E406 through D, naming a missing platform hook, an
   ABI object, or the duplicate/unresolved symbol, with the linker text as a
   note. Returns 406 when a diagnostic was added, else 0. */
int ldmsg_report(Diags *d, const char *text, const char *target);

#endif
