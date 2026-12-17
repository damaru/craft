/* M5c c11: canonical region-slot sequence of a type
 * (spec/borrow-checker.md §10.6; plan Interface `TyView.slots`).
 *
 * `ty_slots` enumerates every region occurrence of a type in canonical
 * depth-first order, and records the variance of the occurrence relative to
 * the whole type (a `SirSlot` carries the region kind, the identity of a
 * named lifetime parameter, and the composed `SirVariance`).
 *
 * Order:
 *   - str: its one region;
 *   - ref/mut/slice/slice_mut/own/gc/array/ptr: the borrow region (for a
 *     borrow) then the element;
 *   - function type: parameters in order, then the result; parameter slots
 *     are composed contravariantly, result slots covariantly;
 *   - closure types `ref/mut/own/gc` of a function type follow the borrow
 *     rule for the outer region and the function rule for the pointee
 *     (`mut` makes the whole pointee invariant);
 *   - tuple: elements in order;
 *   - ADT: lifetime arguments in order, then type arguments; their per-slot
 *     variance comes from the declaration variance (c10), with `Held(a, T)`
 *     treated like `mut(a, T)` (covariant in `a`, invariant in `T`) and
 *     interior-mutability heads invariant in their type parameters;
 *   - dyn_ref/dyn_mut/dyn_own: the lifetime argument first (covariant, also
 *     for `dyn_own(R + a)`), then erased payload arguments invariantly;
 *   - type parameters, primitives, vec/mask: no slots (an abstract `T` has no
 *     body-local region occurrence).
 *
 * The callback returns the total number of slots; when `out` is non-NULL and
 * `cap` is smaller than the total, only the first `cap` slots are written.
 *
 * Exposed prototype (no shared header declares it yet):
 *   uint32_t ty_slots(TyCtx *tc, const Type *t, SirSlot *out, uint32_t cap);
 */

#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "sema/types.h"
#include "sir/tyview.h"

SirVariance variance_compose(SirVariance outer, SirVariance inner);
void variance_of_adt(TyCtx *tc, const Type *adt,
                     SirVariance *life, uint32_t nlife,
                     SirVariance *type, uint32_t ntype);

typedef struct SlotWalk {
    TyCtx *tc;
    const TyHost *host;
    SirSlot *out;
    uint32_t cap;
    uint32_t n;
} SlotWalk;

static const Type *slot_norm(const Type *t) {
    t = ty_prune(t);
    while (t && t->kind == TY_CONST && t->elem)
        t = ty_prune(t->elem);
    return t;
}

static bool adt_is_held(const TyHost *h, const void *decl) {
    uint32_t f;

    if (!h || !h->flags || !decl)
        return false;
    f = h->flags(h->self, decl, NULL);
    return (f & ADF_HELD) != 0;
}

static void slot_emit(SlotWalk *w, const Region *r, SirVariance var) {
    if (w->out && w->n < w->cap) {
        SirSlot *s = &w->out[w->n];

        if (!r || r->k == RG_ELIDED || r->k == RG_INFER) {
            s->kind = (uint8_t)SRK_ELIDED;
            s->id = 0;
        } else if (r->k == RG_STATIC) {
            s->kind = (uint8_t)SRK_STATIC;
            s->id = 0;
        } else {
            s->kind = (uint8_t)SRK_PARAM;
            s->id = r->idx;
        }
        s->var = (uint8_t)var;
    }
    w->n++;
}

static void slot_walk(SlotWalk *w, const Type *ty, SirVariance outer);

static void slot_adt(SlotWalk *w, const Type *u, SirVariance outer) {
    SirVariance *life = NULL, *type = NULL;
    uint32_t i;

    if (u->nrg)
        life = (SirVariance *)xcalloc(u->nrg, sizeof *life);
    if (u->n)
        type = (SirVariance *)xcalloc(u->n, sizeof *type);
    if (adt_is_held(w->host, u->decl)) {
        for (i = 0; i < u->nrg; i++) {
            life[i] = SV_CO;
            slot_emit(w, u->rgs ? u->rgs[i] : NULL, variance_compose(outer, life[i]));
        }
        for (i = 0; i < u->n; i++)
            slot_walk(w, u->kids ? u->kids[i] : NULL,
                      variance_compose(outer, SV_INV));
    } else {
        if (life || type)
            variance_of_adt(w->tc, u, life, u->nrg, type, u->n);
        for (i = 0; i < u->nrg; i++) {
            SirVariance pv = life[i];

            slot_emit(w, u->rgs ? u->rgs[i] : NULL, variance_compose(outer, pv));
        }
        for (i = 0; i < u->n; i++) {
            SirVariance pv = type[i];

            slot_walk(w, u->kids ? u->kids[i] : NULL,
                      variance_compose(outer, pv));
        }
    }
    free(life);
    free(type);
}

static void slot_walk(SlotWalk *w, const Type *ty, SirVariance outer) {
    const Type *u = slot_norm(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_STR:
        slot_emit(w, u->rg, outer);
        return;
    case TY_REF: case TY_SLICE:
        slot_emit(w, u->rg, outer);
        slot_walk(w, u->elem, outer);
        return;
    case TY_MUT: case TY_SLICE_MUT:
        slot_emit(w, u->rg, outer);
        slot_walk(w, u->elem, variance_compose(outer, SV_INV));
        return;
    case TY_OWN: case TY_GC: case TY_ARRAY:
        slot_walk(w, u->elem, outer);
        return;
    case TY_PTR:
        slot_walk(w, u->elem, variance_compose(outer, SV_INV));
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            slot_walk(w, u->kids ? u->kids[i] : NULL, outer);
        return;
    case TY_FN:
        for (i = 0; i < u->n; i++)
            slot_walk(w, u->kids ? u->kids[i] : NULL,
                      variance_compose(outer, SV_CONTRA));
        slot_walk(w, u->elem, outer);
        return;
    case TY_ADT:
        slot_adt(w, u, outer);
        return;
    case TY_DYN:
        slot_emit(w, u->rg, outer);
        for (i = 0; i < u->n; i++)
            slot_walk(w, u->kids ? u->kids[i] : NULL,
                      variance_compose(outer, SV_INV));
        return;
    case TY_PARAM: case TY_PRIM: case TY_ERR: case TY_VAR:
    case TY_VEC: case TY_MASK: case TY_COUNT:
    default:
        return;
    }
}

uint32_t ty_slots(TyCtx *tc, const Type *t, SirSlot *out, uint32_t cap) {
    SlotWalk w;

    memset(&w, 0, sizeof w);
    w.tc = tc;
    w.host = tc ? tyctx_host(tc) : NULL;
    w.out = out;
    w.cap = cap;
    slot_walk(&w, t, SV_CO);
    return w.n;
}
