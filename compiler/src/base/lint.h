#ifndef SC_BASE_LINT_H
#define SC_BASE_LINT_H

#include "base.h"

typedef enum { LINT_ALLOW, LINT_NOTE, LINT_WARN, LINT_DENY } LintLevel;

#define LINT_LIST(X) \
    X(IMPLICIT_DROP, "implicit_drop", LINT_NOTE) \
    X(UNREACHABLE_CODE, "unreachable_code", LINT_WARN) \
    X(UNUSED_SCOPE_RESULT, "unused_scope_result", LINT_WARN) \
    X(UNWAITED_CHILD, "unwaited_child", LINT_WARN) \
    X(SINGLE_THREAD_DEADLOCK, "single_thread_deadlock", LINT_WARN) \
    X(BLOCKING_IN_TIMED_SCOPE, "blocking_in_timed_scope", LINT_WARN)

typedef enum {
#define X(id, name, lvl) LINT_##id,
    LINT_LIST(X)
#undef X
    LINT_COUNT
} LintId;

const char *lint_name(LintId id);
LintLevel lint_default(LintId id);
const char *lint_level_name(LintLevel lv);                   /* "allow" "note" "warn" "deny" */
bool lint_find(const char *name, LintId *out);
bool lint_parse(const char *spec, LintId *id, LintLevel *lv);    /* "NAME=LEVEL" */

#endif
