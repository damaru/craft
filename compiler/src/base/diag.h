#ifndef SC_BASE_DIAG_H
#define SC_BASE_DIAG_H

#include "base.h"
#include "lint.h"
#include "srcmap.h"

typedef enum { SEV_ERROR, SEV_WARNING, SEV_NOTE } Severity;
typedef struct Diags Diags;

typedef size_t DiagId;
#define DIAG_NONE ((DiagId)-1)

Diags *diags_new(const SrcMap *m);
DiagId diag_add(Diags *d, Severity sev, unsigned code, Pos at, const char *fmt, ...);
void diag_note(Diags *d, DiagId id, Pos at, const char *fmt, ...);
/* The most recently added diagnostic, or DIAG_NONE.  A caller that knows the
   expansion chain can attach notes to a diagnostic another layer just raised. */
DiagId diag_last(const Diags *d);
void diag_fix(Diags *d, DiagId id, Pos from, Pos to, const char *repl, const char *msg);
DiagId diag_lint(Diags *d, LintId lint, Pos at, const char *fmt, ...);
void diags_set_lint(Diags *d, LintId lint, LintLevel lv);
LintLevel diags_lint_level(const Diags *d, LintId lint);
size_t diags_count(const Diags *d, Severity sev);
void diags_print(Diags *d, FILE *out, bool json);         /* sorts, then prints */
void diags_free(Diags *d);

#endif
