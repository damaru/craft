#include "intrin.h"

#include <string.h>

/* The intrinsic table (borrowck interface, intrin.h/intrin.def). Every row of
   intrin.def is reachable by its prelude/std spelling; `intrin_name` and
   `intrin_flags` are indexed by `IntrinId`. */

typedef struct IntrinRow {
    const char *name;
    IntrinId id;
    uint32_t flags;
} IntrinRow;

static const IntrinRow rows[] = {
#define IN(n, id, f) { n, id, (uint32_t)(f) },
#include "intrin.def"
#undef IN
};

uint32_t intrin_flags(IntrinId id) {
    uint32_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
        if (rows[i].id == id)
            return rows[i].flags;
    return 0;
}

const char *intrin_name(IntrinId id) {
    uint32_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
        if (rows[i].id == id)
            return rows[i].name;
    return NULL;
}

IntrinId intrin_by_name(const char *unit_qualified_name) {
    uint32_t i;

    if (!unit_qualified_name)
        return IN_COUNT;
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
        if (strcmp(rows[i].name, unit_qualified_name) == 0)
            return rows[i].id;
    return IN_COUNT;
}
