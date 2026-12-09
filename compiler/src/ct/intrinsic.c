#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"

static CtIntrinsic table[64];
static uint32_t ntable;

const CtIntrinsic *ct_intrinsic(const char *unit, const char *name) {
    for (uint32_t i = 0; i < ntable; i++)
        if (strcmp(table[i].unit, unit) == 0 && strcmp(table[i].name, name) == 0)
            return &table[i];
    return NULL;
}

int ct_register_intrinsic(const char *unit, const char *name, CtIntrinsicFn fn) {
    if (!unit || !name || !fn || ntable == 64)
        return -1;
    if (ct_intrinsic(unit, name))
        return -1;
    table[ntable].unit = unit;
    table[ntable].name = name;
    table[ntable].fn = fn;
    ntable++;
    return 0;
}
