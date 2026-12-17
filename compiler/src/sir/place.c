/* SIR places: rooted access paths (spec/borrow-checker.md §10.1,
   compiler/docs/sir.md "Places").

   A place is a root (local or global) followed by zero or more projections.
   Projections live in the body's arena; sir_place_proj copies the existing
   list on every append, so a SirPlace value is immutable and may be shared
   freely.

   Constant-index places (ISS-706): a PJ_INDEX projection denotes the
   constant index K when key == SIR_NONE and idx holds K; a run-time index
   carries its index local in key (idx is ignored).  Overlap treats a
   run-time index as [*]: it agrees with every constant index and with any
   other run-time index, while two constant indices agree only when their
   values are equal.  SirProj has no separate discriminator for this, so
   key == SIR_NONE is the sentinel (see the header gap noted in the review
   report).

   SirProj.ty is taken to be the type of the place *before* the projection is
   applied (the source type).  That is the only convention under which
   place_through_deref can classify the dereferenced pointer from a place
   alone; the field is not documented in sir.h or docs/sir.md yet. */

#include "sir.h"
#include "tyview.h"

#include <string.h>

/* A place with no projection array (the empty place or a malformed one)
   behaves as if it had no projections. */
static uint32_t place_nproj(const SirPlace *p) {
    return (p && p->proj) ? p->nproj : 0;
}

static bool proj_is_const_index(const SirProj *pr) {
    return pr->kind == PJ_INDEX && pr->key == SIR_NONE;
}

/* The pointer types whose dereference is not an owned box.  own(T) and
   dyn_own(R + a) own their payload; every other dereferenceable view/pointer
   is non-owner (gc is Copy and has no ownership).  Held(a, T) is treated as
   mut(a, T) (Q205). */
static bool is_non_owner_pointer(const TyView *tv, SirTy t) {
    if (!tv || !tv->kind || !t)
        return false;
    switch (tv->kind(tv->cx, t)) {
    case STK_REF:
    case STK_MUT:
    case STK_GC:
    case STK_PTR:
    case STK_DYN_REF:
    case STK_DYN_MUT:
    case STK_HELD:
    case STK_SLICE:
    case STK_SLICE_MUT:
    case STK_STR:
    case STK_CLOSURE_REF:
    case STK_CLOSURE_MUT:
        return true;
    case STK_OWN:
    case STK_DYN_OWN:
    default:
        return false;
    }
}

static bool proj_agrees(const SirProj *a, const SirProj *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case PJ_FIELD:
    case PJ_DOWNCAST:
        return a->idx == b->idx;
    case PJ_INDEX:
        if (proj_is_const_index(a) && proj_is_const_index(b))
            return a->idx == b->idx;
        return true;                /* a run-time index may equal any constant */
    case PJ_DEREF:
        return true;
    default:
        return a->idx == b->idx;
    }
}

SirPlace sir_place_local(SirBody *body, SirLocal local) {
    SirPlace p;

    (void)body;
    p.base = PB_LOCAL;
    p.id = local;
    p.nproj = 0;
    p.proj = NULL;
    return p;
}

SirPlace sir_place_proj(SirBody *body, SirPlace p, SirProj pr) {
    uint32_t oldn, n;
    SirProj *np;

    if (!body || !body->arena)
        return p;
    oldn = p.proj ? p.nproj : 0;
    if (oldn >= UINT32_MAX / (uint32_t)sizeof *np)
        base_alloc_too_large("sir place projections");
    n = oldn + 1;
    np = arena_alloc(body->arena, (size_t)n * sizeof *np);
    if (oldn)
        memcpy(np, p.proj, (size_t)oldn * sizeof *np);
    np[oldn] = pr;
    p.nproj = n;
    p.proj = np;
    return p;
}

SirLocal sir_place_root(const SirPlace *p) {
    return p ? p->id : SIR_NONE;    /* index in the namespace selected by base */
}

bool place_overlaps(const SirPlace *a, const SirPlace *b) {
    uint32_t na, nb, n, i;

    if (!a || !b)
        return false;
    if (a->base != b->base || a->id != b->id)
        return false;
    na = place_nproj(a);
    nb = place_nproj(b);
    n = na < nb ? na : nb;
    for (i = 0; i < n; i++)
        if (!proj_agrees(&a->proj[i], &b->proj[i]))
            return false;
    return true;                    /* equal, or one is a prefix of the other */
}

bool place_through_deref(const SirPlace *p, const TyView *tv,
                         uint32_t *first_deref) {
    uint32_t n, i;

    if (first_deref)
        *first_deref = SIR_NONE;
    if (!p || !p->proj)
        return false;
    n = p->nproj;
    for (i = 0; i < n; i++) {
        if (p->proj[i].kind != PJ_DEREF)
            continue;
        if (first_deref)
            *first_deref = i;
        return is_non_owner_pointer(tv, p->proj[i].ty);
    }
    return false;
}
