#include "check.h"

#include "sema/generics.h"
#include "sema/reqs.h"

/* M5 Send/Sync entry points for later milestones (spec/concurrency.md §3).
   Stub: a later stage replaces this file with sendsync.c, which answers from
   the structural table of `tab/sendsync.def` and honours an explicit
   `unsafe satisfy Send/Sync`; here both predicates answer from the explicit
   satisfactions the M4 satisfaction table holds and from nothing else.

   The answer is a table lookup rather than `req_resolve`: M4's dispatch
   consults `req_builtin` first, whose Send/Sync arm calls the structural
   `GenHooks.send_sync` callback.  Until `check_register_gen_hooks` installs
   the structural hook (which is a no-op in this stub), that callback is
   M4's permissive default and would answer "yes" for every type.  A
   candidate whose first argument one-way matches the type is an explicit
   `satisfy Send`/`Sync`, which is exactly what this stub answers from. */
static bool explicit_sat(CheckCx *cx, PreludeReq k, const Type *t, const char **reason) {
    GenCtx *g;
    ReqId r;
    SatList cands;
    uint32_t i;

    if (reason)
        *reason = NULL;
    if (!cx || !cx->sema)
        return false;
    g = cx->gen ? cx->gen : gen_ctx(cx->sema);
    t = ty_prune(t);
    if (!g || !t || t->kind == TY_PARAM) {
        if (reason)
            *reason = k == PR_SEND ? "a value of no concrete `Send` type"
                                   : "a value of no concrete `Sync` type";
        return false;
    }
    r = req_known(g, k);
    if (!r) {
        if (reason)
            *reason = k == PR_SEND ? "a type with no `Send` satisfaction"
                                   : "a type with no `Sync` satisfaction";
        return false;
    }
    cands = sattab_candidates(g, r, t);
    for (i = 0; i < cands.n; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);
        Subst sb;

        if (!s || !s->nargs || !s->args || !s->args[0])
            continue;
        subst_init(&sb, g->ar);
        if (ty_match(g->tc, s->args[0], t, s->def, &sb))
            return true;
    }
    if (reason)
        *reason = k == PR_SEND
            ? "a type that is not `Send`: no structural `Send` row and no explicit `unsafe satisfy Send` applies"
            : "a type that is not `Sync`: no structural `Sync` row and no explicit `unsafe satisfy Sync` applies";
    return false;
}

bool sendsync_is_send(CheckCx *cx, const Type *t, const char **reason) {
    return explicit_sat(cx, PR_SEND, t, reason);
}

bool sendsync_is_sync(CheckCx *cx, const Type *t, const char **reason) {
    return explicit_sat(cx, PR_SYNC, t, reason);
}

/* Installs the structural Send/Sync hook on the M4 generics context at session
   init (`gen_set_hooks(gen_ctx(cx->sema), &{send_sync})`).  No-op until the
   structural table lands. */
void check_register_gen_hooks(CheckCx *cx) {
    (void)cx;
}
