#include <string.h>
#include "sema/gen_hir.h"

#include "sema/dynobj.h"
#include "sema/traits.h"

/* generics C05: the vtable of one (requirement, payload type) pair
   (generics.md §5, Q135, Q154; Requirement 24).

   The vtable is the constant table a trait object of `R` built over a payload
   of type T carries: one entry per operation of R, in operation order, with
   the bound function the satisfaction `R(T)` names (Sat.binds) and the
   operation's receiver mode. It carries no type identity (Q154): the payload
   appears only in the resolved `Sat`, and `has_drop` records whether the
   payload has a `Drop` satisfaction, which is the extra `drop` entry of a
   `dyn_own(R)` object (spec §5).

   MC-4: a requirement answered by the compiler (`RES_BUILTIN`, the
   operation-free markers Copy/Zeroable/Integer/Plain/Send/Sync) or assumed
   in the body's environment (`RES_ASSUMED`, an abstract payload) has no
   satisfaction record, but §5 does not exclude it from a trait object. It
   yields a vtable with no `Sat` and no bound functions; an assumed
   requirement over an abstract payload keeps one entry per operation with
   `fn == NULL`, which lower instantiates from the concrete satisfaction. NULL
   when R(T) has no satisfaction at all. */

/* An assumed requirement has no satisfaction record in the table: the
   honest case is an abstract payload (a type parameter of the body's
   environment), whose concrete vtable lower builds at instantiation. */
static bool payload_is_param(const Type *payload) {
    return ty_prune(payload) && ty_prune(payload)->kind == TY_PARAM;
}

static bool has_drop_req(GenCtx *g, const Env *e, const Type *payload) {
    ReqId d = req_known(g, PR_DROP);

    if (!d && g->host.wk) {
        Decl dd = g->host.wk(g->host.ud, (uint32_t)PR_DROP);

        if (dd)
            d = req_by_decl(g, genh_canon_def(dd));
    }
    if (d)
        return req_holds(g, e, d, &payload, 1);
    return ty_needs_drop(g->tc, payload);
}

Vtable *dyn_vtable(GenCtx *g, const Env *e, ReqId r, const Type *payload) {
    const Req *req;
    Resolution res;
    Vtable *vt;
    VtEntry *ents = NULL;
    uint32_t i;

    if (!g || !r || !payload)
        return NULL;
    req = req_get(g, r);
    if (!req)
        return NULL;
    res = req_resolve(g, e, r, &payload, 1, RM_STRICT);
    if (res.kind == RES_FOUND && res.sat) {
        /* the ordinary case: a `satisfy` item names every operation */
    } else if (res.kind == RES_BUILTIN && req->nops == 0) {
        /* a compiler-satisfied marker requirement: nothing to bind */
    } else if (res.kind == RES_ASSUMED &&
               (req->nops == 0 || payload_is_param(payload))) {
        /* an assumed requirement in the environment: an abstract payload,
           bound functions resolved per instantiation by lower */
    } else {
        return NULL;
    }
    vt = arena_alloc(g->ar, sizeof *vt);
    memset(vt, 0, sizeof *vt);
    vt->req = r;
    vt->payload = payload;
    vt->sat = res.kind == RES_FOUND ? res.sat : NULL;
    vt->n = req->nops;
    if (vt->n) {
        ents = arena_alloc(g->ar, (size_t)vt->n * sizeof *ents);
        memset(ents, 0, (size_t)vt->n * sizeof *ents);
    }
    for (i = 0; i < req->nops; i++) {
        const ReqOp *op = &req->ops[i];
        uint32_t k;

        ents[i].op = i;
        ents[i].fn = NULL;
        ents[i].self = op ? op->self : SELF_NONE;
        for (k = 0; res.sat && k < res.sat->nbinds; k++)
            if (res.sat->binds && res.sat->binds[k].op == i) {
                ents[i].fn = res.sat->binds[k].fn;
                break;
            }
    }
    vt->ents = ents;
    vt->has_drop = has_drop_req(g, e, payload);
    return vt;
}
