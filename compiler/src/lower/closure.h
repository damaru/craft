#ifndef SC_LOWER_CLOSURE_H
#define SC_LOWER_CLOSURE_H
#include "base.h"
#include "lower/emit.h"
#include "lower/lower.h"
typedef struct ClosureInfo ClosureInfo;
bool emit_closure_create(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_closure_call(Emit *e, const SirCall *call, const char *dst);
#endif
