#ifndef SC_LOWER_INTRIN_H
#define SC_LOWER_INTRIN_H

/* lower/lower run-time intrinsic emitter table. */

#include "base.h"
#include "sir/intrin.h"
#include "lower/view.h"

typedef struct Emit Emit;

typedef void (*IntrinEmitFn)(Emit *e, const SirCall *c, const char *dst);

typedef struct IntrinDef {
    const char *unit, *name;
    IntrinEmitFn emit;
    bool ct_only;
} IntrinDef;

const IntrinDef *intrin_find(const char *unit, const char *name);
extern const IntrinDef *const intrin_groups[];
void intrin_register_emit(uint16_t intrin_id, IntrinEmitFn fn);
IntrinEmitFn intrin_get_emit(uint16_t intrin_id);

#endif
