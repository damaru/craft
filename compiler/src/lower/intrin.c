/* lower i10: run-time intrinsic emitter table and lookup helpers. */

#include "lower/intrin.h"
#include "lower/emit_int.h"

#include <string.h>

#include "sir/intrin.h"

extern void intrin_int_method_wrap(Emit *, const SirCall *, const char *);
extern void intrin_float_method_wrap(Emit *, const SirCall *, const char *);

static IntrinEmitFn intrin_emits[IN_COUNT];

const IntrinDef *intrin_find(const char *unit, const char *name) {
    const IntrinDef *const *groups;
    size_t g;

    if (!unit || !name)
        return NULL;
    groups = (const IntrinDef *const *)intrin_groups;
    if (!groups)
        return NULL;
    for (g = 0; groups[g] != NULL; g++) {
        const IntrinDef *grp = groups[g];
        size_t i;

        if (!grp)
            continue;
        for (i = 0; ; i++) {
            const IntrinDef *d = &grp[i];

            if (!d->unit && !d->name)
                break;
            if (!d->unit || !d->name)
                continue;
            if (strcmp(d->unit, unit) == 0 &&
                strcmp(d->name, name) == 0)
                return d;
        }
    }
    if (strcmp(unit, "prelude/ints.craft") == 0 && strchr(name, '.') != NULL) {
        static const IntrinDef int_method_def = {
            "prelude/ints.craft", "*", intrin_int_method_wrap, false
        };
        return &int_method_def;
    }
    if (strcmp(unit, "prelude/floats.craft") == 0 && strchr(name, '.') != NULL) {
        static const IntrinDef float_method_def = {
            "prelude/floats.craft", "*", intrin_float_method_wrap, false
        };
        return &float_method_def;
    }
    return NULL;
}

void intrin_register_emit(uint16_t intrin_id, IntrinEmitFn fn) {
    if (intrin_id >= IN_COUNT)
        return;
    intrin_emits[intrin_id] = fn;
}

IntrinEmitFn intrin_get_emit(uint16_t intrin_id) {
    if (intrin_id >= IN_COUNT)
        return NULL;
    return intrin_emits[intrin_id];
}
