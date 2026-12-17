#ifndef SC_CHECK_INTRIN_RULES_H
#define SC_CHECK_INTRIN_RULES_H

/* Checker meaning of the `intrin.def` flags (M5d d12; spec/concurrency.md
 * §3, spec/borrow-checker.md §10.6/§10.11, compiler/docs/sir.md "Intrinsics").
 *
 * SIR lowers concurrency to intrinsic calls.  This module owns the shared
 * reading of their flags so the region, liveness, Send/Sync and fact passes
 * agree on one operand convention:
 *
 *   IF_SCOPE_ENTER   `IN_SCOPE_ENTER`: returns the scope token; the terminator
 *                    block gets one scope-region variable (c18 allocates them
 *                    in block order, `ir_scope_enter_rank` /
 *                    `ir_scope_enter_block` name them, and
 *                    `ir_scope_var_for_block` / `ir_scope_var_for_token`
 *                    map them onto `RegionCx`).
 *   IF_SCOPE_ARG     `args[0]` is the scope token:
 *                    - `IN_TASK_START`: args[0] token, args[1] child closure,
 *                      args[2..] captures (borrow captures are explicit REF
 *                      temps, one per capture; `ir_task_capture` and
 *                      `ir_capture_class` expose them).
 *                    - `IN_SCOPE_BARRIER`: args[0] token, args[1..] the Task
 *                      handles of the scope (`ir_barrier_handle`).
 *                    - `IN_SCOPE_TAKE_ERR` and `IN_SELECT`: args[0] token.
 *   IF_CAPTURES      the call is an E304 site (d17 checks moved values,
 *                    captured borrows and the task result).
 *   IF_BARRIER       the call is a use of every Task handle of its scope.
 *   IF_MAY_BLOCK     the call may block; it is a use for liveness/scope
 *                    rules (`ir_term_may_block`, `ir_may_block_count`).
 *
 * The scope token is a local produced by the `IN_SCOPE_ENTER` destination;
 * `ir_scope_enter_block_for_token` traces an operand back to that call's
 * block.  `ir_scope_var_for_token` then yields the scope's region variable.
 *
 * The header is private to the checker (and its unit tests). */

#include "base.h"
#include "sir/intrin.h"
#include "sir/sir.h"
#include "region.h"

/* True when T is a TM_CALL of an intrinsic.  *ID and *FLAGS receive the
 * IntrinId and its intrin.def flag bits when non-NULL. */
bool ir_call_intrin(const SirTerm *t, IntrinId *id, uint32_t *flags);

/* Intrinsic flag bits of T (0 when T is not an intrinsic call). */
uint32_t ir_call_flags(const SirTerm *t);

/* Flag predicates over call terminators (all false for non-intrinsic calls). */
bool ir_is_scope_enter(const SirTerm *t);
bool ir_is_scope_arg(const SirTerm *t);
bool ir_is_task_start(const SirTerm *t);
bool ir_is_barrier(const SirTerm *t);
bool ir_is_may_block(const SirTerm *t);

/* May-block terminator: an intrinsic call with IF_MAY_BLOCK. */
bool ir_term_may_block(const SirTerm *t);
uint32_t ir_may_block_count(const SirBody *b);
bool ir_block_has_may_block(const SirBody *b, SirBlock blk);

/* ---- scope regions ---- */

/* Number of IN_SCOPE_ENTER calls in B (one per block terminator). */
uint32_t ir_scope_enter_count(const SirBody *b);

/* True when block BLK's terminator is an IN_SCOPE_ENTER call. */
bool ir_scope_enter_at(const SirBody *b, SirBlock blk);

/* Block holding the RANK-th IN_SCOPE_ENTER call (0-based, block order), or
 * SIR_NONE when RANK is out of range. */
SirBlock ir_scope_enter_block(const SirBody *b, uint32_t rank);

/* Block-order rank (0-based) of the IN_SCOPE_ENTER call at BLK, or SIR_NONE
 * when BLK is not a scope-enter block. */
uint32_t ir_scope_enter_rank(const SirBody *b, SirBlock blk);

/* Root local of the whole-local destination place P, or SIR_NONE.  Also
 * accepts a projected local destination and returns its root. */
SirLocal ir_dest_local(const SirPlace *p);

/* Root local of a SO_COPY/SO_MOVE operand's place, or SIR_NONE. */
SirLocal ir_arg_local(const SirOperand *op);

/* Block of the IN_SCOPE_ENTER call whose destination is the local the scope
 * token operand names, or SIR_NONE when it cannot be identified. */
SirBlock ir_scope_enter_block_for_token(const SirBody *b,
                                        const SirOperand *token);

/* Region variable allocated for the scope introduced by the IN_SCOPE_ENTER
 * call at BLK (delegates to regions_scope_var), or SIR_NONE. */
RVar ir_scope_var_for_block(const RegionCx *rcx, SirBlock blk);

/* Region variable of the scope named by a scope-token operand. */
RVar ir_scope_var_for_token(const RegionCx *rcx, const SirBody *b,
                            const SirOperand *token);

/* ---- task starts ---- */

/* One IN_TASK_START site, read from its TM_CALL terminator.  `token`,
 * `child` and `capture` point into the call's argument array; `capture`
 * has `ncapture` contiguous entries.  `dest_local` is the task handle or
 * result destination's root local, or SIR_NONE when the result is discarded. */
typedef struct IrTaskStart {
    SirBlock block;
    const SirTerm *term;
    Pos pos;
    uint32_t narg;
    const SirOperand *token;       /* args[0] (IF_SCOPE_ARG) */
    const SirOperand *child;       /* args[1]: child closure value */
    const SirOperand *capture;     /* args[2..] */
    uint32_t ncapture;
    SirLocal dest_local;
} IrTaskStart;

uint32_t ir_task_start_count(const SirBody *b);

/* Fill *OUT when T is an IN_TASK_START call in BLK. */
bool ir_task_start_from_term(const SirBody *b, SirBlock blk, const SirTerm *t,
                             IrTaskStart *out);

/* Fill *OUT when BLK's terminator is an IN_TASK_START call. */
bool ir_task_start_at(const SirBody *b, SirBlock blk, IrTaskStart *out);

const SirOperand *ir_task_token(const SirTerm *t);
const SirOperand *ir_task_child(const SirTerm *t);
uint32_t ir_task_capture_count(const SirTerm *t);
const SirOperand *ir_task_capture(const SirTerm *t, uint32_t i);

/* ---- barrier handles ---- */

uint32_t ir_barrier_handle_count(const SirTerm *t);
const SirOperand *ir_barrier_handle(const SirTerm *t, uint32_t i);

/* ---- capture classification ---- */

typedef enum {
    IR_CAP_VALUE,           /* a moved/captured value (not a borrow) */
    IR_CAP_BORROW_SHARED,   /* ref/slice/str/dyn_ref/ref closure */
    IR_CAP_BORROW_MUT,      /* mut/slice_mut/dyn_mut/Held/mut closure */
    IR_CAP_OTHER            /* type unavailable */
} IrCaptureClass;

/* Type of an operand: its own `ty`, else the root local/global type from the
 * body's tables (SO_COPY/SO_MOVE place).  NULL when unknown. */
SirTy ir_operand_type(const SirBody *b, const SirOperand *op);

/* Classify one capture/resource operand from its type through the body's
 * TyView.  A borrow capture is shared or exclusive and is checked for
 * `Sync`/`Send` respectively by d17; a value capture is checked for `Send`. */
IrCaptureClass ir_capture_class(const SirBody *b, const SirOperand *op);
bool ir_capture_is_borrow(const SirBody *b, const SirOperand *op);

#endif /* SC_CHECK_INTRIN_RULES_H */
