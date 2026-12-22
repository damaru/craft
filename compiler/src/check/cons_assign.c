/* borrowck e10: outlives constraints for rvalues
 * (spec/borrow-checker.md §10.4, §10.6; compiler/docs/sir.md "Region
 * inference" item 4).
 *
 * `cons_rvalue` handles the assignment rvalues:
 *   - `RV_USE`: slots flow from the operand to the destination according to
 *     the destination slot variance;
 *   - `RV_REF`: a fresh loan region `rl` contains the destination's slot 0
 *     (`rl: dst_slot0`), and a reborrow through `*m` with `m` of type
 *     `mut(a, T)` (or `Held(a, T)`, treated like `mut`) adds `a: rl`;
 *   - `RV_AGG`: each operand's slots flow into the matching destination
 *     slots (tuple/array elements in order; struct/enum fields map onto the
 *     type's canonical parameter slots);
 *   - `RV_CAST`: slot flow adapted to the cast kind (dyn coercion, raw
 *     pointer conversions); `dyn_own(R + a)` payload obligations are added
 *     from the generics stage's table in `cons_ret.c`;
 *   - `RV_BOX`: the boxed value flows into the box's pointee slots;
 *   - `RV_CLOSURE`: closure capture constraints (`cons_ret.c`).
 *
 * A `Held(a, T)` slot is treated as `mut(a, T)`: its lifetime is covariant
 * and a reborrow through it carries the same `a: rl` relation. */

#include <stdlib.h>
#include <string.h>

#include "check/cons.h"
#include "check/regvars.h"
#include "sir/tyview.h"

static bool tv_kind_is(const TyView *tv, SirTy ty, SirTyKind want) {
    if (!tv || !tv->kind || !ty)
        return false;
    return tv->kind(tv->cx, ty) == want;
}

static bool kind_is_mut_like(SirTyKind k) {
    return k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT ||
           k == STK_CLOSURE_MUT || k == STK_HELD;
}

static void cons_use(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                     SirPt at) {
    ConsSlot *src = NULL, *ds = NULL;
    uint32_t nsrc, nd;

    if (!rv->ops || rv->n == 0)
        return;
    nsrc = cons_operand_slots(cc, &rv->ops[0], &src);
    nd = cons_place_slots(cc, dst, &ds);
    cons_flow_between(cc, src, nsrc, ds, nd, false, at, RS_ASSIGN);
    free(src);
    free(ds);
}

/* True when RV_REF's borrowed place is a reborrow of a mut-like view
 * (including Held): either `*m` with `m` mut-like, or a slice_mut/dyn_mut
 * view borrowed through its own place (the implicit Q77 reborrow and the
 * plain slice reborrow). Fills *A_VAR with the region variable of the
 * source view's lifetime slot 0. */
static bool reborrow_source_var(ConsCtx *cc, const SirPlace *p, RVar *a_var) {
    const TyView *tv = cc->body->tv;
    uint32_t nproj;
    SirPlace src;
    ConsSlot *bs = NULL;
    uint32_t nb;

    *a_var = SIR_NONE;
    if (!p || !tv || !tv->kind)
        return false;
    nproj = p->proj ? p->nproj : 0;
    if (nproj > 0 && p->proj[nproj - 1u].kind == PJ_DEREF &&
        p->proj[nproj - 1u].ty &&
        kind_is_mut_like(tv->kind(tv->cx, p->proj[nproj - 1u].ty))) {
        src = *p;
        src.nproj = nproj - 1u;
    } else {
        SirTy pty = cons_place_type(cc, p);

        if (!pty || !kind_is_mut_like(tv->kind(tv->cx, pty)))
            return false;
        src = *p;
    }
    nb = cons_place_slots(cc, &src, &bs);
    if (nb > 0 && bs)
        *a_var = bs[0].var;
    free(bs);
    return *a_var != SIR_NONE;
}

static void cons_ref(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                     SirPt at) {
    ConsSlot *ds = NULL;
    uint32_t nd;
    RVar d0 = SIR_NONE, rl, a = SIR_NONE;

    nd = cons_place_slots(cc, dst, &ds);
    if (nd > 0 && ds)
        d0 = ds[0].var;
    free(ds);

    rl = cons_new_var(cc->rcx);
    if (rl == SIR_NONE)
        return;
    if (d0 != SIR_NONE)
        cons_add(cc->rcx, rl, d0, at, RS_ASSIGN);    /* rl: dst_slot0 */
    if (reborrow_source_var(cc, &rv->place, &a))
        cons_add(cc->rcx, a, rl, at, RS_ASSIGN);     /* a: rl */
}

static void cons_agg(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                     SirPt at) {
    ConsSlot *ds = NULL;
    uint32_t nd, i, cursor = 0;

    nd = cons_place_slots(cc, dst, &ds);
    if (nd == 0) {
        free(ds);
        return;
    }
    for (i = 0; i < rv->n; i++) {
        const SirOperand *op = &rv->ops[i];
        ConsSlot *ss = NULL;
        uint32_t ns, j;

        if (op->kind == SO_CONST)
            continue;
        ns = cons_operand_slots(cc, op, &ss);
        for (j = 0; j < ns; j++) {
            uint32_t di = (cursor + j) % nd;

            cons_flow_var(cc, ss[j].var, ds[di].var, ds[di].variance, at,
                          RS_ASSIGN);
        }
        if (ns)
            cursor = (cursor + ns) % nd;
        free(ss);
    }
    free(ds);
}

static void cons_box(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                     SirPt at) {
    ConsSlot *ss = NULL, *ds = NULL;
    uint32_t ns, nd;

    if (!rv->ops || rv->n == 0)
        return;
    ns = cons_operand_slots(cc, &rv->ops[0], &ss);
    nd = cons_place_slots(cc, dst, &ds);
    cons_flow_between(cc, ss, ns, ds, nd, false, at, RS_ASSIGN);
    free(ss);
    free(ds);
}

static void cons_cast(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                      SirPt at) {
    ConsSlot *ss = NULL, *ds = NULL;
    uint32_t ns, nd, si = 0, di = 0, j, n;
    const TyView *tv = cc->body->tv;

    if (!rv->ops || rv->n == 0)
        return;
    ns = cons_operand_slots(cc, &rv->ops[0], &ss);
    nd = cons_place_slots(cc, dst, &ds);
    switch (rv->sub) {
    case (uint8_t)SCK_DYN:
        if (tv_kind_is(tv, rv->ty, STK_DYN_OWN)) {
            /* dyn_own(R + a): the payload obligations arrive from the generics stage's table
             * (`cons_dyn_obligations`). The cast's own lifetime bound is
             * covariant in `a` (§10.6), so its slot flows into the
             * destination's slot like any other region occurrence. */
            SirOperand cast_ty;
            ConsSlot *ts = NULL;
            uint32_t nt;

            memset(&cast_ty, 0, sizeof cast_ty);
            cast_ty.kind = (uint8_t)SO_CONST;
            cast_ty.ty = rv->ty;
            nt = cons_operand_slots(cc, &cast_ty, &ts);
            cons_flow_between(cc, ts, nt, ds, nd, false, at, RS_ASSIGN);
            free(ts);
            break;
        }
        /* dyn_ref/dyn_mut: slot 0 is the lifetime bound, the rest are the
         * erased payload arguments (invariant), matching the source slots. */
        n = ns < nd ? ns : nd;
        for (j = 0; j < n; j++)
            cons_flow_var(cc, ss[j].var, ds[j].var, ds[j].variance, at,
                          RS_ASSIGN);
        break;
    case (uint8_t)SCK_BORROW_TO_RAW:
        /* ref(b, T) -> ptr(T): drop the borrow lifetime slot b. */
        si = 1u;
        break;
    case (uint8_t)SCK_RAW_TO_BORROW:
        /* ptr(T) -> ref(b, T): the new borrow lifetime is dst slot 0. */
        di = 1u;
        break;
    default:
        break;
    }
    if (rv->sub == (uint8_t)SCK_BORROW_TO_RAW ||
        rv->sub == (uint8_t)SCK_RAW_TO_BORROW) {
        uint32_t navail_s = ns > si ? ns - si : 0;
        uint32_t navail_d = nd > di ? nd - di : 0;

        n = navail_s < navail_d ? navail_s : navail_d;
        for (j = 0; j < n; j++) {
            uint8_t var = ds[di + j].variance;

            if (ss[si + j].variance == (uint8_t)SV_INV)
                var = (uint8_t)SV_INV;
            cons_flow_var(cc, ss[si + j].var, ds[di + j].var, var, at,
                          RS_ASSIGN);
        }
    } else if (rv->sub != (uint8_t)SCK_DYN &&
               !tv_kind_is(tv, rv->ty, STK_DYN_OWN)) {
        n = ns < nd ? ns : nd;
        for (j = 0; j < n; j++)
            cons_flow_var(cc, ss[j].var, ds[j].var, ds[j].variance, at,
                          RS_ASSIGN);
    }
    free(ss);
    free(ds);
}

void cons_rvalue(ConsCtx *cc, const SirRvalue *rv, const SirPlace *dst,
                 SirPt at) {
    if (!cc || !cc->rcx || !cc->body || !rv)
        return;
    switch (rv->kind) {
    case RV_USE:
        cons_use(cc, rv, dst, at);
        break;
    case RV_REF:
        cons_ref(cc, rv, dst, at);
        break;
    case RV_AGG:
        cons_agg(cc, rv, dst, at);
        break;
    case RV_CAST:
        cons_cast(cc, rv, dst, at);
        break;
    case RV_BOX:
        cons_box(cc, rv, dst, at);
        break;
    case RV_CLOSURE:
        cons_closure_rvalue(cc, rv, dst, at);
        break;
    case RV_UNARY:
    case RV_BINARY:
    case RV_LEN:
    case RV_DISCR:
    default:
        break;
    }
}
