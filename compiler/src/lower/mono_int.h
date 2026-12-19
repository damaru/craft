#ifndef SC_LOWER_MONO_INT_H
#define SC_LOWER_MONO_INT_H

#include "base.h"
#include "base/arena.h"
#include "lower/lower.h"
#include "lower/mono.h"

struct CheckCx;

typedef struct MonoEnt {
    const Inst *in;
    const struct HirDef *def;
    const Type *const *targs;
    size_t ntargs;
    const ConstTerm *const *cargs;
    size_t ncargs;
    SirBody *body;
    uint8_t body_state;               /* 0 new, 1 active, 2 done, 3 failed */
    const char *cname;                /* cached C name */
} MonoEnt;

struct Mono {
    Arena *a;
    LowerOpts o;
    TyCtx *tc;
    GenCtx *gen;
    struct CheckCx *chk;
    MonoEnt *v;
    size_t n, cap;
    size_t head;
    MonoEnt *cur;
};

MonoEnt *mono_find_ent(Mono *m, const Inst *in);

#endif
