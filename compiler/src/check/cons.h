#ifndef SC_CHECK_CONS_H
#define SC_CHECK_CONS_H

/* Private interface of the borrowck region-constraint passes (e13):
 * `regions.c` (driver and shared helpers), `cons_assign.c` (rvalue flow
 * constraints), `cons_call.c` (call instantiation and argument/result flow)
 * and `cons_ret.c` (return, closure captures, scope/task regions and dyn
 * payload obligations). This header is private to the checker. */

#include "base.h"
#include "check/check.h"
#include "check/liveness.h"
#include "check/region.h"
#include "check/sigcache.h"
#include "sir/sir.h"
#include "sir/tyview.h"

typedef struct ConsCtx {
    CheckCx *cx;
    SirBody *body;
    RegionCx *rcx;
    const Live *live;
} ConsCtx;

/* One region occurrence of a type, with its variance relative to the type. */
typedef struct ConsSlot {
    RVar var;               /* SIR_NONE when no region variable is available */
    uint8_t variance;       /* SirVariance */
} ConsSlot;

/* ---- shared helpers (regions.c) ---- */

void cons_add(RegionCx *rcx, RVar longer, RVar shorter, SirPt at, RegReason reason);
RVar cons_new_var(RegionCx *rcx);
void cons_push_call(RegionCx *rcx, const CallInst *ci);

/* Canonical slots of TY into a heap buffer (caller frees); *N_OUT is the
 * total slot count. */
SirSlot *cons_type_slots(const TyView *tv, SirTy ty, uint32_t *n_out);
uint32_t cons_type_slot_count(const TyView *tv, SirTy ty);

/* Region occurrences of a place or operand, mapped to region variables.
 * *OUT is heap-allocated (caller frees); returns the slot count. */
uint32_t cons_place_slots(ConsCtx *cc, const SirPlace *place, ConsSlot **out);
SirTy cons_place_type(ConsCtx *cc, const SirPlace *place);
uint32_t cons_operand_slots(ConsCtx *cc, const SirOperand *op, ConsSlot **out);

/* Emit flow constraints from SRC to DST using VARIANCE. */
void cons_flow_var(ConsCtx *cc, RVar src, RVar dst, uint8_t variance,
                   SirPt at, RegReason reason);
void cons_flow_src_slots(ConsCtx *cc, const ConsSlot *src, uint32_t nsrc,
                         const RVar *dstvars, uint32_t ndst, SirPt at,
                         RegReason reason);
void cons_flow_dst_slots(ConsCtx *cc, const RVar *srcvars, uint32_t nsrc,
                         const ConsSlot *dst, uint32_t ndst, SirPt at,
                         RegReason reason);
void cons_flow_between(ConsCtx *cc, const ConsSlot *src, uint32_t nsrc,
                       const ConsSlot *dst, uint32_t ndst,
                       bool variance_of_src, SirPt at, RegReason reason);

/* ---- constraint passes ---- */

void cons_rvalue(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                 SirPt at);                                            /* cons_assign.c */
void cons_call_term(ConsCtx *cc, const SirTerm *t, SirPt at);          /* cons_call.c */
void cons_ret_term(ConsCtx *cc, SirBlock blk, const SirTerm *t, SirPt at); /* cons_ret.c */
void cons_closure_rvalue(ConsCtx *cc, const SirRvalue *rv,
                         const SirPlace *dst, SirPt at);               /* cons_ret.c */
void cons_dyn_obligations(ConsCtx *cc);                                /* cons_ret.c */

#endif /* SC_CHECK_CONS_H */
