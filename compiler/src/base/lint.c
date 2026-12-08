#include "lint.h"

#include <string.h>

typedef struct {
    const char *name;
    LintLevel def;
} Row;

static const Row rows[] = {
#define X(id, name, lvl) { name, lvl },
    LINT_LIST(X)
#undef X
};

const char *lint_name(LintId id) {
    if (id >= LINT_COUNT)
        return "?";
    return rows[id].name;
}

LintLevel lint_default(LintId id) {
    if (id >= LINT_COUNT)
        return LINT_ALLOW;
    return rows[id].def;
}

const char *lint_level_name(LintLevel lv) {
    switch (lv) {
    case LINT_ALLOW: return "allow";
    case LINT_NOTE: return "note";
    case LINT_WARN: return "warn";
    case LINT_DENY: return "deny";
    }
    return "?";
}

static bool level_parse(const char *s, LintLevel *out) {
    static const LintLevel levels[] = { LINT_ALLOW, LINT_NOTE, LINT_WARN, LINT_DENY };

    for (size_t i = 0; i < sizeof levels / sizeof levels[0]; i++)
        if (strcmp(s, lint_level_name(levels[i])) == 0) {
            *out = levels[i];
            return true;
        }
    return false;
}

bool lint_find(const char *name, LintId *out) {
    for (size_t i = 0; i < LINT_COUNT; i++)
        if (strcmp(name, rows[i].name) == 0) {
            *out = (LintId)i;
            return true;
        }
    return false;
}

bool lint_parse(const char *spec, LintId *id, LintLevel *lv) {
    const char *eq = strchr(spec, '=');
    size_t n;
    char name[64];
    LintLevel level;

    if (!eq || eq == spec)
        return false;
    n = (size_t)(eq - spec);
    if (n >= sizeof name || eq[1] == 0)
        return false;
    memcpy(name, spec, n);
    name[n] = 0;
    if (!lint_find(name, id))
        return false;
    if (!level_parse(eq + 1, &level))
        return false;
    *lv = level;
    return true;
}
