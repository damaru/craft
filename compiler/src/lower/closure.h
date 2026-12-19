#ifndef SC_LOWER_CLOSURE_H
#define SC_LOWER_CLOSURE_H
#include "base.h"
#include "lower/emit.h"
#include "lower/lower.h"
typedef struct ClosureInfo ClosureInfo;
bool emit_closure_create(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_closure_call(Emit *e, const SirCall *call, const char *dst);
const char *emit_closure_cname(Emit *e, const char *parent_cname, uint32_t ci);
const char *emit_closure_env_name(Emit *e, const char *parent_cname, uint32_t ci);
uint32_t emit_closure_upvar_count(const SirBody *cb);
const char *emit_closure_ensure_env(Emit *e, const SirBody *cb,
                                    const char *parent_cname, uint32_t ci);
bool emit_closure_needs_env_param(const SirBody *parent, uint32_t ci,
                                  const SirBody *cb);
#endif
