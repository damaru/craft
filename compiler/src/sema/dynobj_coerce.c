#include <string.h>
#include "sema/gen_hir.h"

#include "sema/dynobj.h"
#include "sema/tc.h"
#include "sema/traits.h"

/* generics C06: coercion to a trait object (generics.md §5, Q135, Q154;
   Requirement 25).

   The outcomes, in the order checked:

     - DCO_MODE: the source is not a borrow or `own` (no `&x`, `^x` or `own(T)`
       form), or its access mode cannot become this object's kind
       (`own` to `dyn_ref`/`dyn_mut`, `^x` to `dyn_ref`);
     - DCO_SHARED_TO_MUT: a shared borrow to `dyn_mut` (Q27);
     - DCO_BORROW_IN_OWN: a borrow payload (`ref`/`mut`) to `dyn_own`, which
       requires an owned payload;
     - DCO_NOT_OBJECT_SAFE: `R` is not a protocol or is not object safe
       (dyn_object_safe);
     - DCO_NO_SAT: `R(payload)` has no implementation (dyn_vtable is NULL);
     - DCO_BOUND: the source type does not implement a `Send`/`Sync` bound
       written in the object type. The structural answer is asked through
       `req_builtin`, i.e. the borrow checker's `GenHooks.send_sync`, and the implementation
       table (`unsafe implement Send/Sync`), exactly as for a `where` predicate;
     - DCO_OK.

   A `dyn_own(R + a)` coercion with a named lifetime bound records one
   `DynOutlives { expr, payload, bound = a, at }` obligation for the enclosing
   definition (g->curenv's owner, the definition whose body is being checked);
   borrowck reads it with `gen_dyn_obligations` and checks that every lifetime in
   the payload outlives `a` (Requirement 25). No region is checked here. */

/* ---- the per-definition obligation table ---- */

typedef struct DynObligList {
    Decl fn;
    DynOutlives *v;
    uint32_t n, cap;
} DynObligList;

struct DynObligTable {
    DynObligList *v;
    uint32_t n, cap;
};

static DynObligList *oblig_list(GenCtx *g, Decl fn, bool make) {
    DynObligList *l;
    uint32_t i;

    if (!g)
        return NULL;
    if (!g->dynob) {
        if (!make)
            return NULL;
        g->dynob = arena_alloc(g->ar, sizeof *g->dynob);
        memset(g->dynob, 0, sizeof *g->dynob);
    }
    for (i = 0; i < g->dynob->n; i++)
        if (g->dynob->v[i].fn == fn)
            return &g->dynob->v[i];
    if (!make)
        return NULL;
    if (g->dynob->n == g->dynob->cap) {
        uint32_t cap = g->dynob->cap ? g->dynob->cap * 2u : 4u;
        DynObligList *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (g->dynob->n)
            memcpy(nv, g->dynob->v, (size_t)g->dynob->n * sizeof *nv);
        g->dynob->v = nv;
        g->dynob->cap = cap;
    }
    l = &g->dynob->v[g->dynob->n++];
    memset(l, 0, sizeof *l);
    l->fn = fn;
    return l;
}

static void oblig_add(GenCtx *g, Decl fn, const DynOutlives *ob) {
    DynObligList *l = oblig_list(g, fn, true);

    if (!l)
        return;
    if (l->n == l->cap) {
        uint32_t cap = l->cap ? l->cap * 2u : 4u;
        DynOutlives *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (l->n)
            memcpy(nv, l->v, (size_t)l->n * sizeof *nv);
        l->v = nv;
        l->cap = cap;
    }
    l->v[l->n++] = *ob;
}

uint32_t gen_dyn_obligations(const GenCtx *g, Decl fn, const DynOutlives **out) {
    DynObligList *l;

    if (out)
        *out = NULL;
    if (!g || !g->dynob)
        return 0;
    l = oblig_list((GenCtx *)(void *)g, fn, false);
    if (!l)
        return 0;
    if (out)
        *out = l->v;
    return l->n;
}

/* ---- the coercion ---- */

static bool dyn_bound_ok(GenCtx *g, const Env *e, PreludeReq k, const Type *src) {
    ReqId r = req_known(g, k);

    if (!r && g->host.wk) {
        Decl d = g->host.wk(g->host.ud, (uint32_t)k);

        if (d)
            r = req_by_decl(g, d);
    }
    if (r)
        return req_holds(g, e, r, &src, 1);
    return req_builtin(g, e, k, src);
}

/* The definition whose coercion this is: the generic body's environment
   when one is installed, else the type checker's current function (MC-2: a non-generic
   body's obligation used to land under the NULL declaration). */
static Decl enclosing_decl(GenCtx *g) {
    if (!g)
        return NULL;
    if (g->curenv)
        return g->curenv->gen ? g->curenv->gen->owner : NULL;
    if (g->tcx && g->tcx->fn)
        return g->tcx->fn;
    return NULL;
}

DynCoerceRes dyn_coerce(GenCtx *g, const Env *e, const Type *src, const Type *dyn_ty, DynCoerce *out,
                        const void *expr, Pos at) {
    DynKind m;
    DynKind sk;
    uint8_t bits;
    const Region *outlives = NULL;
    const Type *payload;
    ReqId rid;
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;
    Vtable *vt;
    DynBounds b;

    if (out) {
        out->vt = NULL;
        memset(&out->bounds, 0, sizeof out->bounds);
    }
    if (!g || !g->tc || !src || !dyn_ty || dyn_ty->kind != TY_DYN)
        return DCO_MODE;
    src = ty_prune(src);
    switch (src ? src->kind : TY_ERR) {
    case TY_REF: sk = DYN_REF; break;
    case TY_MUT: sk = DYN_MUT; break;
    case TY_OWN: sk = DYN_OWN; break;
    default: return DCO_MODE;
    }
    m = (DynKind)(dyn_ty->aux & 3);
    bits = (uint8_t)(dyn_ty->aux >> 2);
    if (m == DYN_OWN && dyn_ty->rg && dyn_ty->rg->k == RG_NAMED)
        outlives = dyn_ty->rg;

    /* Access mode and object kind. */
    if (m == DYN_REF) {
        if (sk != DYN_REF)
            return DCO_MODE;
    } else if (m == DYN_MUT) {
        if (sk == DYN_REF)
            return DCO_SHARED_TO_MUT;
        if (sk != DYN_MUT)
            return DCO_MODE;
    } else if (m == DYN_OWN) {
        if (sk != DYN_OWN)
            return DCO_BORROW_IN_OWN;
    } else {
        return DCO_MODE;
    }

    rid = req_by_decl(g, genh_canon_def(dyn_ty->decl));
    if (!rid)
        return DCO_NOT_OBJECT_SAFE;
    if (!dyn_object_safe(g, rid, &bad, &why))
        return DCO_NOT_OBJECT_SAFE;
    payload = src->elem;
    if (!payload)
        return DCO_MODE;
    /* MC-3: a written payload `R(P)` names the payload, so the source's
       payload Q must be the same type. Regions are ignored as
       everywhere in H4's type comparisons (shape). */
    if (dyn_ty->n > 1)
        return DCO_MODE;
    if (dyn_ty->n == 1 && (!dyn_ty->kids || !dyn_ty->kids[0] ||
                           ty_prune(payload)->shape !=
                               ty_prune(dyn_ty->kids[0])->shape))
        return DCO_MODE;
    vt = dyn_vtable(g, e, rid, payload);
    if (!vt)
        return DCO_NO_SAT;
    if ((bits & DB_SEND) && !dyn_bound_ok(g, e, PR_SEND, src))
        return DCO_BOUND;
    if ((bits & DB_SYNC) && !dyn_bound_ok(g, e, PR_SYNC, src))
        return DCO_BOUND;

    b.bits = bits;
    b.outlives = outlives;
    if (out) {
        out->vt = vt;
        out->bounds = b;
    }
    if (outlives) {
        DynOutlives ob;

        ob.expr = expr;
        ob.payload = payload;
        ob.bound = outlives;
        ob.at = at;
        oblig_add(g, enclosing_decl(g), &ob);
    }
    return DCO_OK;
}
