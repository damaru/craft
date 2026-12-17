/* M5d d12: checker meaning of the `intrin.def` flags (spec/concurrency.md
 * §3, spec/borrow-checker.md §10.6/§10.11, compiler/docs/sir.md
 * "Intrinsics").  See intrin_rules.h for the operand convention this file
 * fixes for the region, liveness, Send/Sync and fact passes. */

#include <string.h>

#include "intrin_rules.h"
#include "regvars.h"

#include "sir/tyview.h"

/* ---- call and flag predicates ---- */

bool ir_call_intrin(const SirTerm *t, IntrinId *id, uint32_t *flags) {
    IntrinId iid;
    uint32_t fl;

    if (!t || t->kind != (uint8_t)TM_CALL)
        return false;
    if (t->u.call.callee.kind != (uint8_t)CL_INTRINSIC)
        return false;
    iid = (IntrinId)t->u.call.callee.intrinsic;
    if ((uint32_t)iid >= (uint32_t)IN_COUNT)
        return false;
    fl = intrin_flags(iid);
    if (id)
        *id = iid;
    if (flags)
        *flags = fl;
    return true;
}

uint32_t ir_call_flags(const SirTerm *t) {
    uint32_t fl = 0;

    if (!ir_call_intrin(t, NULL, &fl))
        return 0;
    return fl;
}

bool ir_is_scope_enter(const SirTerm *t) {
    return (ir_call_flags(t) & (uint32_t)IF_SCOPE_ENTER) != 0;
}

bool ir_is_scope_arg(const SirTerm *t) {
    return (ir_call_flags(t) & (uint32_t)IF_SCOPE_ARG) != 0;
}

bool ir_is_task_start(const SirTerm *t) {
    return (ir_call_flags(t) & (uint32_t)IF_CAPTURES) != 0;
}

bool ir_is_barrier(const SirTerm *t) {
    return (ir_call_flags(t) & (uint32_t)IF_BARRIER) != 0;
}

bool ir_is_may_block(const SirTerm *t) {
    return (ir_call_flags(t) & (uint32_t)IF_MAY_BLOCK) != 0;
}

bool ir_term_may_block(const SirTerm *t) {
    return ir_is_may_block(t);
}

uint32_t ir_may_block_count(const SirBody *b) {
    uint32_t i, n = 0;

    if (!b || !b->blocks)
        return 0;
    for (i = 0; i < b->nblocks; i++)
        if (ir_term_may_block(&b->blocks[i].term))
            n++;
    return n;
}

bool ir_block_has_may_block(const SirBody *b, SirBlock blk) {
    if (!b || !b->blocks || blk >= b->nblocks)
        return false;
    return ir_term_may_block(&b->blocks[blk].term);
}

/* ---- scope regions ---- */

uint32_t ir_scope_enter_count(const SirBody *b) {
    uint32_t i, n = 0;

    if (!b || !b->blocks)
        return 0;
    for (i = 0; i < b->nblocks; i++)
        if (ir_scope_enter_at(b, i))
            n++;
    return n;
}

bool ir_scope_enter_at(const SirBody *b, SirBlock blk) {
    if (!b || !b->blocks || blk >= b->nblocks)
        return false;
    return ir_is_scope_enter(&b->blocks[blk].term);
}

SirBlock ir_scope_enter_block(const SirBody *b, uint32_t rank) {
    uint32_t i, r = 0;

    if (!b || !b->blocks)
        return SIR_NONE;
    for (i = 0; i < b->nblocks; i++) {
        if (!ir_scope_enter_at(b, i))
            continue;
        if (r == rank)
            return i;
        r++;
    }
    return SIR_NONE;
}

uint32_t ir_scope_enter_rank(const SirBody *b, SirBlock blk) {
    uint32_t i, r = 0;

    if (!b || !b->blocks || blk >= b->nblocks)
        return SIR_NONE;
    for (i = 0; i < b->nblocks; i++) {
        if (!ir_scope_enter_at(b, i))
            continue;
        if (i == blk)
            return r;
        r++;
    }
    return SIR_NONE;
}

SirLocal ir_dest_local(const SirPlace *p) {
    if (!p || p->base != (uint8_t)PB_LOCAL || p->id >= SIR_NONE)
        return SIR_NONE;
    return p->id;
}

SirLocal ir_arg_local(const SirOperand *op) {
    if (!op || (op->kind != (uint8_t)SO_COPY && op->kind != (uint8_t)SO_MOVE))
        return SIR_NONE;
    return ir_dest_local(&op->place);
}

SirBlock ir_scope_enter_block_for_token(const SirBody *b,
                                        const SirOperand *token) {
    SirLocal want;

    if (!b || !b->blocks || !token)
        return SIR_NONE;
    want = ir_arg_local(token);
    if (want == SIR_NONE || want >= b->nlocals)
        return SIR_NONE;
    for (uint32_t i = 0; i < b->nblocks; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (!ir_scope_enter_at(b, i))
            continue;
        if (t->u.call.dest.base == (uint8_t)PB_LOCAL &&
            t->u.call.dest.id == want)
            return i;
    }
    return SIR_NONE;
}

RVar ir_scope_var_for_block(const RegionCx *rcx, SirBlock blk) {
    if (!rcx || !rcx->body || !ir_scope_enter_at(rcx->body, blk))
        return SIR_NONE;
    return regions_scope_var(rcx, blk);
}

RVar ir_scope_var_for_token(const RegionCx *rcx, const SirBody *b,
                            const SirOperand *token) {
    SirBlock blk;

    if (!rcx || !b)
        return SIR_NONE;
    blk = ir_scope_enter_block_for_token(b, token);
    if (blk == SIR_NONE)
        return SIR_NONE;
    return ir_scope_var_for_block(rcx, blk);
}

/* ---- task starts ---- */

static const SirOperand *call_arg(const SirTerm *t, uint32_t i) {
    if (!t || t->kind != (uint8_t)TM_CALL || !t->u.call.args)
        return NULL;
    if (i >= t->u.call.nargs)
        return NULL;
    return &t->u.call.args[i];
}

uint32_t ir_task_start_count(const SirBody *b) {
    uint32_t i, n = 0;

    if (!b || !b->blocks)
        return 0;
    for (i = 0; i < b->nblocks; i++)
        if (ir_is_task_start(&b->blocks[i].term))
            n++;
    return n;
}

bool ir_task_start_from_term(const SirBody *b, SirBlock blk, const SirTerm *t,
                             IrTaskStart *out) {
    if (out)
        memset(out, 0, sizeof *out);
    if (!b || !t || !ir_is_task_start(t))
        return false;
    if (out) {
        out->block = blk;
        out->term = t;
        out->pos = t->org.pos;
        out->narg = t->u.call.nargs;
        out->token = call_arg(t, 0);
        out->child = call_arg(t, 1);
        out->ncapture = t->u.call.nargs > 2 ? t->u.call.nargs - 2 : 0;
        out->capture = out->ncapture ? &t->u.call.args[2] : NULL;
        out->dest_local = ir_dest_local(&t->u.call.dest);
    }
    return true;
}

bool ir_task_start_at(const SirBody *b, SirBlock blk, IrTaskStart *out) {
    if (out)
        memset(out, 0, sizeof *out);
    if (!b || !b->blocks || blk >= b->nblocks)
        return false;
    return ir_task_start_from_term(b, blk, &b->blocks[blk].term, out);
}

const SirOperand *ir_task_token(const SirTerm *t) {
    if (!ir_is_task_start(t))
        return NULL;
    return call_arg(t, 0);
}

const SirOperand *ir_task_child(const SirTerm *t) {
    if (!ir_is_task_start(t))
        return NULL;
    return call_arg(t, 1);
}

uint32_t ir_task_capture_count(const SirTerm *t) {
    if (!t || !ir_is_task_start(t))
        return 0;
    return t->u.call.nargs > 2 ? t->u.call.nargs - 2 : 0;
}

const SirOperand *ir_task_capture(const SirTerm *t, uint32_t i) {
    if (!t || !ir_is_task_start(t))
        return NULL;
    if (i >= ir_task_capture_count(t))
        return NULL;
    return &t->u.call.args[2 + i];
}

/* ---- barrier handles ---- */

uint32_t ir_barrier_handle_count(const SirTerm *t) {
    if (!t || !ir_is_barrier(t))
        return 0;
    return t->u.call.nargs > 1 ? t->u.call.nargs - 1 : 0;
}

const SirOperand *ir_barrier_handle(const SirTerm *t, uint32_t i) {
    if (!t || !ir_is_barrier(t))
        return NULL;
    if (i >= ir_barrier_handle_count(t))
        return NULL;
    return &t->u.call.args[1 + i];
}

/* ---- capture classification ---- */

SirTy ir_operand_type(const SirBody *b, const SirOperand *op) {
    if (!op)
        return NULL;
    if (op->ty)
        return op->ty;
    if (op->kind != (uint8_t)SO_COPY && op->kind != (uint8_t)SO_MOVE)
        return NULL;
    if (!b)
        return NULL;
    if (op->place.base == (uint8_t)PB_LOCAL) {
        if (b->locals && op->place.id < b->nlocals)
            return b->locals[op->place.id].ty;
        return NULL;
    }
    if (op->place.base == (uint8_t)PB_GLOBAL) {
        if (b->globals && op->place.id < b->nglobals)
            return b->globals[op->place.id].ty;
        return NULL;
    }
    return NULL;
}

IrCaptureClass ir_capture_class(const SirBody *b, const SirOperand *op) {
    SirTy ty = ir_operand_type(b, op);
    const TyView *tv;
    SirTyKind k;

    if (!ty)
        return IR_CAP_OTHER;
    tv = b ? b->tv : NULL;
    if (!tv || !tv->kind)
        return IR_CAP_OTHER;
    k = tv->kind(tv->cx, ty);
    switch (k) {
    case STK_REF:
    case STK_SLICE:
    case STK_STR:
    case STK_DYN_REF:
    case STK_CLOSURE_REF:
        return IR_CAP_BORROW_SHARED;
    case STK_MUT:
    case STK_SLICE_MUT:
    case STK_DYN_MUT:
    case STK_CLOSURE_MUT:
    case STK_HELD:
        return IR_CAP_BORROW_MUT;
    default:
        return IR_CAP_VALUE;
    }
}

bool ir_capture_is_borrow(const SirBody *b, const SirOperand *op) {
    IrCaptureClass c = ir_capture_class(b, op);

    return c == IR_CAP_BORROW_SHARED || c == IR_CAP_BORROW_MUT;
}
