/* Send/Sync obligations at `IN_TASK_START` (borrowck; spec/concurrency.md §3;
 * Q57; compiler/docs/sir.md "Globals, GC and Send/Sync").
 *
 * `sendsync_run` walks every basic block of one SIR body and checks each
 * `IN_TASK_START` call terminator (`intrin_rules.h` operand convention:
 * args[0] the scope token, args[1] the child closure/value, args[2..] the
 * captures):
 *
 *   - the child value moved into the task must be `Send`;
 *   - every captured value must be `Send`;
 *   - every captured borrow must have a `Send` type. A borrow capture is an
 *     explicit `REF` temporary: a shared capture has type `ref(_, T)`, which
 *     is `Send` only when `T: Sync`; an exclusive capture has type
 *     `mut(_, T)`, which is `Send` only when `T: Send`;
 *   - the task result type `R` (from the child closure's function result, or
 *     the `Task(s, R)` destination type when the child type does not carry
 *     it) must be `Send`.
 *
 * A violation is E304 naming the value, its type and the missing
 * requirement; `ss_body_type_ok` supplies the leaf component reason from the
 * structural table (tab/sendsync.def) and any explicit `unsafe satisfy`.
 *
 * The top-level `const` Sync obligation of spec/borrow-checker.md §10.9 is a
 * unit-level declaration check (unit_checks), not a per-body one; a body's
 * `globals` table lists only referenced globals and would report it once per
 * referencing function. */

#include <stdio.h>
#include <string.h>

#include "check.h"

#include "base/codes.h"
#include "intern.h"
#include "intrin_rules.h"
#include "sendsync.h"
#include "sir/intrin.h"
#include "sir/tyview.h"
#include "vec.h"

typedef struct SsRun {
    CheckCx *cx;
    const SirBody *b;
    int errs;
} SsRun;

static Pos ss_pos(const SirOrigin *org, const SirBody *b) {
    if (org && (org->pos.file != 0 || org->pos.off != 0))
        return org->pos;
    return b ? b->pos : (Pos){ 0, 0 };
}

static const char *ss_name_of(const SirBody *b, const SirPlace *p) {
    const char *s;

    if (!b || !p)
        return "value";
    if (p->base == (uint8_t)PB_LOCAL && b->locals && p->id < b->nlocals) {
        s = b->locals[p->id].name ? intern_str_any(b->locals[p->id].name) : NULL;
        if (s && s[0])
            return s;
    } else if (p->base == (uint8_t)PB_GLOBAL && b->globals &&
               p->id < b->nglobals) {
        s = b->globals[p->id].name ? intern_str_any(b->globals[p->id].name) : NULL;
        if (s && s[0])
            return s;
    }
    return "value";
}

static const char *ss_operand_name(const SirBody *b, const SirOperand *op) {
    if (!op || (op->kind != (uint8_t)SO_COPY && op->kind != (uint8_t)SO_MOVE))
        return "value";
    return ss_name_of(b, &op->place);
}

static SirTy ss_operand_ty(const SirBody *b, const SirOperand *op) {
    return ir_operand_type(b, op);
}

/* The child function type behind a closure type, or NULL. */
static SirTy ss_closure_fn(const SirBody *b, SirTy ty) {
    const TyView *tv = b ? b->tv : NULL;
    SirTyKind k;

    if (!tv || !tv->kind || !tv->arg || !ty)
        return NULL;
    k = tv->kind(tv->cx, ty);
    switch (k) {
    case STK_CLOSURE_REF:
    case STK_CLOSURE_MUT:
    case STK_CLOSURE_OWN:
    case STK_CLOSURE_GC:
        return tv->arg(tv->cx, ty, 0);
    case STK_FN:
        return ty;
    default:
        return NULL;
    }
}

/* Result type of a child function type (the last TyView arg of STK_FN). */
static SirTy ss_fn_result(const SirBody *b, SirTy fn) {
    const TyView *tv = b ? b->tv : NULL;
    uint32_t n;

    if (!tv || !tv->kind || !tv->nargs || !tv->arg || !fn)
        return NULL;
    if (tv->kind(tv->cx, fn) != STK_FN)
        return NULL;
    n = tv->nargs(tv->cx, fn);
    if (n == 0)
        return NULL;
    return tv->arg(tv->cx, fn, n - 1);
}

/* The `R` of `Task(s, R)` when DEST carries the handle type. */
static SirTy ss_task_dest_result(CheckCx *cx, const SirBody *b, SirTy ty) {
    const TyView *tv = b ? b->tv : NULL;

    if (!tv || !tv->kind || !tv->arg || !ty)
        return NULL;
    if (tv->kind(tv->cx, ty) != STK_STRUCT)
        return NULL;
    if (!ss_body_head_is(cx, b, ty, "Task"))
        return NULL;
    if (tv->nargs && tv->nargs(tv->cx, ty) > 0)
        return tv->arg(tv->cx, ty, 0);
    if (tv->nfields && tv->field && tv->nfields(tv->cx, ty) > 0)
        return tv->field(tv->cx, ty, 0);
    return NULL;
}

static SirTy ss_task_result(CheckCx *cx, const SirBody *b,
                            const IrTaskStart *ts) {
    SirTy child, fn, res = NULL;

    if (!b || !b->tv || !ts)
        return NULL;
    child = ss_operand_ty(b, ts->child);
    fn = ss_closure_fn(b, child);
    if (fn)
        res = ss_fn_result(b, fn);
    if (res)
        return res;
    if (ts->term && ts->term->u.call.dest.base == (uint8_t)PB_LOCAL &&
        ts->term->u.call.dest.id != SIR_NONE) {
        SirLocal d = ts->term->u.call.dest.id;

        if (b->locals && d < b->nlocals) {
            res = b->locals[d].ty;
            if (res)
                return ss_task_dest_result(cx, b, res);
        }
    }
    return NULL;
}

static void ss_emit(SsRun *r, Pos at, const char *fmt, const char *name,
                    const char *tybuf, const char *reason) {
    if (!r || !r->cx || !r->cx->diags)
        return;
    if (!reason || !reason[0])
        reason = "the type is not `Send`";
    (void)diag_add(r->cx->diags, SEV_ERROR, E_304, at, fmt, name, tybuf,
                   reason);
    r->errs++;
}

static void ss_check_moved(SsRun *r, const SirOperand *op, Pos at) {
    SirTy ty = ss_operand_ty(r->b, op);
    const char *reason = NULL;
    char tybuf[192];
    const char *name;

    if (!ty)
        return;
    if (ss_body_type_ok(r->cx, r->b, ty, false, &reason))
        return;
    ss_body_format_type(r->cx, r->b, ty, tybuf, sizeof tybuf);
    name = ss_operand_name(r->b, op);
    ss_emit(r, at,
            "value `%s` of type `%s` moved into a task is not `Send`: %s",
            name, tybuf, reason);
}

static void ss_check_capture(SsRun *r, const SirOperand *op, Pos at) {
    SirTy ty = ss_operand_ty(r->b, op);
    IrCaptureClass cls;
    const char *reason = NULL;
    char tybuf[192];
    const char *name;

    if (!ty)
        return;
    if (ss_body_type_ok(r->cx, r->b, ty, false, &reason))
        return;
    ss_body_format_type(r->cx, r->b, ty, tybuf, sizeof tybuf);
    name = ss_operand_name(r->b, op);
    cls = ir_capture_class(r->b, op);
    if (cls == IR_CAP_BORROW_SHARED)
        ss_emit(r, at,
                "shared borrow `%s` of type `%s` captured by a task requires `Sync`: %s",
                name, tybuf, reason);
    else if (cls == IR_CAP_BORROW_MUT)
        ss_emit(r, at,
                "exclusive borrow `%s` of type `%s` captured by a task is not `Send` (it requires `Send` of the referent): %s",
                name, tybuf, reason);
    else
        ss_emit(r, at,
                "value `%s` of type `%s` captured by a task is not `Send`: %s",
                name, tybuf, reason);
}

static void ss_check_result(SsRun *r, const IrTaskStart *ts, Pos at) {
    SirTy res = ss_task_result(r->cx, r->b, ts);
    const char *reason = NULL;
    char tybuf[192];

    if (!res)
        return;
    if (ss_body_type_ok(r->cx, r->b, res, false, &reason))
        return;
    ss_body_format_type(r->cx, r->b, res, tybuf, sizeof tybuf);
    if (!reason || !reason[0])
        reason = "the type is not `Send`";
    if (r->cx && r->cx->diags) {
        (void)diag_add(r->cx->diags, SEV_ERROR, E_304, at,
                       "task result of type `%s` is not `Send`: %s",
                       tybuf, reason);
        r->errs++;
    }
}

int sendsync_run(CheckCx *cx, const SirBody *b) {
    SsRun r;
    uint32_t bi, i;

    if (!cx || !b)
        return 0;
    memset(&r, 0, sizeof r);
    r.cx = cx;
    r.b = b;
    if (!b->blocks)
        return 0;
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirBlockData *bd = &b->blocks[bi];
        IrTaskStart ts;

        if (!ir_task_start_from_term(b, bi, &bd->term, &ts))
            continue;
        {
            Pos at = ss_pos(&bd->term.org, b);

            if (ts.child)
                ss_check_moved(&r, ts.child, at);
            for (i = 0; ts.capture && i < ts.ncapture; i++)
                ss_check_capture(&r, &ts.capture[i], at);
            ss_check_result(&r, &ts, at);
        }
    }
    return r.errs;
}
