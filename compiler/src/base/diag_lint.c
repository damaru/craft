#include "diag_int.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static char *vfmt(const char *fmt, va_list ap) {
    va_list cp;
    int n;
    char *s;

    va_copy(cp, ap);
    n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0)
        n = 0;
    s = xmalloc((size_t)n + 1);
    s[0] = 0;
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    return s;
}

void diags_set_lint(Diags *d, LintId lint, LintLevel lv) {
    if ((size_t)lint < LINT_COUNT)
        d->lint[lint] = lv;
}

LintLevel diags_lint_level(const Diags *d, LintId lint) {
    if ((size_t)lint >= LINT_COUNT)
        return LINT_ALLOW;
    return d->lint[lint];
}

DiagId diag_lint(Diags *d, LintId lint, Pos at, const char *fmt, ...) {
    LintLevel lv = diags_lint_level(d, lint);
    Severity sev;
    va_list ap;
    char *msg;
    DiagId id;

    switch (lv) {
    case LINT_ALLOW: return DIAG_NONE;
    case LINT_NOTE: sev = SEV_NOTE; break;
    case LINT_DENY: sev = SEV_ERROR; break;
    default: sev = SEV_WARNING; break;
    }
    va_start(ap, fmt);
    msg = vfmt(fmt, ap);
    va_end(ap);
    id = diag_add(d, sev, 0, at, "%s", msg);
    free(msg);
    if (id != DIAG_NONE)
        d->v[id].lint = (int)lint;
    return id;
}
