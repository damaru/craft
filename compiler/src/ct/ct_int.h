#ifndef SC_CT_CT_INT_H
#define SC_CT_CT_INT_H

/* Internal interfaces shared by the M2d compile-time files. */

#include "base.h"
#include "strbuf.h"
#include "ct.h"
#include "value.h"
#include "sema/hir.h"

struct CtCtx {
    Sema *sema;
    HirUnit *unit;
    HirScope *scope;
    uint32_t seq;
    uint64_t steps, budget;
    uint32_t depth, max_depth;
    HirDef *fn;                                 /* the function being interpreted */
    struct CtFrame { HirDef *fn; Pos call; } *frames;
    uint32_t nframes, capframes;
    bool trapping;                              /* a trap already reported */
};

struct CtCall { const CtIntrinsic *in; const CtVal *args; uint32_t nargs; Pos pos; };
struct CtArg { HirDef *param; const CtVal *val; };

CtVal *ctv_new(CtCtx *cx, CtKind k);
CtVal *ctv_int(CtCtx *cx, int64_t v, int bits, bool sgn);
CtVal *ctv_bool(CtCtx *cx, bool b);
CtVal *ctv_copy(CtCtx *cx, const CtVal *v);
bool   ctv_eq(const CtVal *a, const CtVal *b);
void   ctv_print(Sb *out, const CtVal *v);
const char *ctv_kind_name(CtKind k);

int ct_step(CtCtx *cx, Pos at);                 /* 1 when the budget is exhausted (E600 already reported) */
int ct_frame_push(CtCtx *cx, HirDef *fn, Pos call);
void ct_frame_pop(CtCtx *cx);
void ct_trap(CtCtx *cx, unsigned code, Pos at, const char *fmt, ...);

int ct_arith_bin(CtCtx *cx, uint32_t op, const CtVal *a, const CtVal *b, Pos at, CtVal **out);
int ct_arith_un(CtCtx *cx, uint32_t op, const CtVal *a, Pos at, CtVal **out);
int ct_cast(CtCtx *cx, const CtVal *v, int bits, bool sgn, Pos at, CtVal **out);

#endif
