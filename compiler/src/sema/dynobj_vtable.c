#include <string.h>
#include "sema/gen_hir.h"

#include "sema/dynobj.h"
#include "sema/traits.h"

/* M4c C05: the vtable of one (requirement, payload type) pair
   (generics.md §5, Q135, Q154; Requirement 24).

   The vtable is the constant table a trait object of `R` built over a payload
   of type T carries: one entry per operation of R, in operation order, with
   the bound function the satisfaction `R(T)` names (Sat.binds) and the
   operation's receiver mode.  It carries no type identity (Q154): the payload
   appears only in the resolved `Sat`, and `has_drop` records whether the
   payload has a `Drop` satisfaction, which is the extra `drop` entry of a
   `dyn_own(R)` object (spec §5).  NULL when R(T) has no satisfaction. */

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
    if (res.kind != RES_FOUND || !res.sat)
        return NULL;
    vt = arena_alloc(g->ar, sizeof *vt);
    memset(vt, 0, sizeof *vt);
    vt->req = r;
    vt->payload = payload;
    vt->sat = res.sat;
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
        for (k = 0; k < res.sat->nbinds; k++)
            if (res.sat->binds && res.sat->binds[k].op == i) {
                ents[i].fn = res.sat->binds[k].fn;
                break;
            }
    }
    vt->ents = ents;
    vt->has_drop = has_drop_req(g, e, payload);
    return vt;
}
