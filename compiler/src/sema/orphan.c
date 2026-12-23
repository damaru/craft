#include "sema/reqs.h"

/* generics A11: where an implementation may be written (rules.md H.3, Q95, Q138).

   Place 1 is the unit that declares the protocol, place 2 the unit that
   declares the head type of the first argument. The head is found by peeling
   the transparent wrappers of Q138 from the outside, one at a time, and taking
   the first declared `struct` or `enum` reached (rules.md H.3): reaching a
   builtin (`ptr`, a tuple, a function or closure, `dyn_*`), `str`, a primitive
   or a type parameter first means there is no head, so only place 1 is legal.

   Note on unions: rules.md H.3 and Q138 both say "the first declared `struct`
   or `enum` constructor", so a `union` is not a head here, although
   Requirement 6 of the generics plan lists unions. The spec wins (report).

   `Drop`, `Deref`, `DerefMut`, `Send` and `Sync` (`RQ_UNIT_ONLY`) do not move
   with the head: they are written only in the unit that declares the type,
   and the first argument must be the declared type itself, never a wrapper,
   so `implement Drop(ref(a, Vec(T)))` is BAD everywhere.

   All `prelude/` units count as one unit (decision). */

static bool host_flags(const GenCtx *g, Decl d, uint32_t *out) {
    const TyHost *h = tyctx_host(g->tc);

    if (!h || !h->flags)
        return false;
    *out = h->flags(h->self, d, NULL);
    return true;
}

static bool is_prelude(const GenCtx *g, Unit u) {
    return g->host.unit_is_prelude && g->host.unit_is_prelude(g->host.ud, u);
}

static bool unit_same(const GenCtx *g, Unit a, Unit b) {
    if (a == b)
        return true;
    return is_prelude(g, a) && is_prelude(g, b);
}

Head orphan_head(const GenCtx *g, const Type *t) {
    Head h = { false, NULL };
    uint32_t flags = 0;

    while (t) {
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
        case TY_SLICE:
        case TY_SLICE_MUT:
        case TY_ARRAY:
            t = t->elem;
            continue;
        default:
            break;
        }
        break;
    }
    if (!t || t->kind != TY_ADT || !t->decl)
        return h;
    if (!host_flags(g, t->decl, &flags))
        return h;
    if (!(flags & (ADF_STRUCT | ADF_ENUM)))
        return h;
    h.has = true;
    h.decl = t->decl;
    return h;
}

Place orphan_place(const GenCtx *g, const Sat *s) {
    const Req *req;
    const Type *first;

    if (!s)
        return PLACE_BAD;
    req = req_get(g, s->req);
    if (!req)
        return PLACE_BAD;

    if (req->flags & RQ_UNIT_ONLY) {
        /* The type's own unit, with the declared type itself as first
           argument (rules.md H.3, last bullet). */
        if (!s->nargs || !s->args[0] || s->args[0]->kind != TY_ADT || !s->args[0]->decl)
            return PLACE_BAD;
        if (!g->host.decl_unit)
            return PLACE_BAD;
        return unit_same(g, s->unit, g->host.decl_unit(g->host.ud, s->args[0]->decl))
            ? PLACE_OK : PLACE_BAD;
    }

    if (unit_same(g, s->unit, req->unit))
        return PLACE_OK;

    first = s->nargs ? s->args[0] : NULL;
    if (first) {
        Head head = orphan_head(g, first);

        if (head.has && g->host.decl_unit
            && unit_same(g, s->unit, g->host.decl_unit(g->host.ud, head.decl)))
            return PLACE_OK;
    }
    /* A prelude protocol is implemented for a primitive only in the prelude
       (G.4.0); a primitive has no head, so place 2 already failed above. */
    return PLACE_BAD;
}
