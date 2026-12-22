#include <string.h>
#include "sema/gen_hir.h"

#include "sema/reqs.h"

#include "hash.h"
#include "map.h"

/* generics A20: the SatHost the type checker's typer queries (typer.h, Requirement 20).

   typeck owns the desugaring of `==`, `<`, indexing, `for` and `Deref` and asks
   whether a requirement holds; generics answers from this table. The four SatResult
   values are the type checker's, not ours:

     SAT_MATCH found (or assumed, or a compiler answer) - and
                        `out_args` carries the satisfaction's arguments, which
                        typeck uses to learn the item type of a `for`;
     SAT_NOMATCH nothing matched;
     SAT_WHERE_FAILED a candidate matched and its `where` failed. typeck turns
                        this into E505 *except* for the "satisfies Iterator"
                        query of §8.5 (Q185), where it falls through to
                        IntoIter - so the host must report it, not hide it;
     SAT_STUCK an argument still holds an inference variable.

   `op` returns the function a satisfaction binds to an operation of the
   requirement (Requirement 26: the vtable and the lowering stage's monomorphisation read the
   same list). `self` is NULL: the GenCtx is recovered from the TyCtx the
   caller passes, so a context can be installed without a shared mutable host
   record (see sat_host_install). Every recovery is NULL-checked: a TyCtx
   that was never installed (or was forgotten when its GenCtx was freed)
   answers "nothing" instead of dereferencing a null GenCtx.

   A satisfaction that claims to satisfy a requirement but does not bind one
   of its declared operations is a *declaration* error: B.5 makes the bindings
   complete, and the generics stage's check_sat rejects the missing one with
   E508. generics has no declaration checker yet, so until generics lands, `op` returns
   NULL for such an operation - the same answer as for an operation the
   requirement does not declare - and typeck reports the missing implementation at
   the call site. */

static Map *host_map;                   /* TyCtx* -> GenCtx*, grown by sat_host_install */

static GenCtx *host_ctx(TyCtx *tc) {
    GenCtx *g;

    if (!host_map || !tc)
        return NULL;
    g = map_get(host_map, tc);
    /* A stale entry (its arena freed) is impossible: gen_free forgets it. The
       TyCtx check is belt and braces. */
    if (!g || g->tc != tc)
        return NULL;
    return g;
}

static SatResult host_query(void *self, TyCtx *tc, const void *req, const Type *const *args,
                            uint32_t n, const Type *const **out_args, const void **out_sat) {
    GenCtx *g = host_ctx(tc);
    const Env *e;
    ReqId r;
    Resolution res;
    const Type **improved = NULL;

    (void)self;
    if (out_args)
        *out_args = NULL;
    if (out_sat)
        *out_sat = NULL;
    if (!g || !req)
        return SAT_NOMATCH;
    r = req_by_decl(g, genh_canon_def(req));
    if (!r)
        return SAT_NOMATCH;
    e = gen_env(g);
    res = req_resolve(g, e, r, args, n, RM_STRICT);
    switch (res.kind) {
    case RES_FOUND:
        if (out_sat)
            *out_sat = res.sat;
        if (out_args) {
            /* Requirement 22: a determining requirement improves the rest of
               the tuple from the unique satisfaction, so `for x in it` needs no
               annotation of the item type. Otherwise Requirement 20's
               `out_args` is the matched satisfaction's argument tuple after
               substitution, which fills a hole the caller passed (the type checker's index
               desugar queries `Index*` with a fresh variable for the element
               type and reads it back from here; the host contract,
               typer.h, says out_args "may bind variables"). */
            if (req_improve(g, e, r, args, n, &improved)) {
                *out_args = improved;
            } else if (res.sat && res.sat->nargs == n) {
                const Type **matched = arena_alloc(g->ar, (size_t)n * sizeof *matched);
                uint32_t i;

                for (i = 0; i < n; i++)
                    matched[i] = res.sat->args[i]
                        ? ty_apply(g->tc, res.sat->args[i], &res.sb) : args[i];
                *out_args = matched;
            } else {
                *out_args = args;
            }
        }
        return SAT_MATCH;
    case RES_ASSUMED:
    case RES_BUILTIN:
        if (out_args)
            *out_args = args;
        return SAT_MATCH;
    case RES_WHERE_FAILED:
        if (out_sat)
            *out_sat = res.sat;
        return SAT_WHERE_FAILED;
    case RES_STUCK:
        return SAT_STUCK;
    case RES_CYCLE:
    case RES_NONE:
        break;
    }
    return SAT_NOMATCH;
}

static const void *host_op(void *self, TyCtx *tc, const void *sat, Sym op_name) {
    const Sat *s = sat;
    GenCtx *g;
    const Req *r;
    int idx;
    uint32_t i;

    (void)self;
    if (!s)
        return NULL;
    g = host_ctx(tc);
    /* A TyCtx the host was never installed for (the state of the compiler
       today, EB-4), one installed for another TyCtx, or one whose GenCtx has
       been freed: there is no requirement table to read, so no operation. */
    if (!g)
        return NULL;
    r = req_get(g, s->req);
    if (!r)
        return NULL;
    idx = req_op_index(r, op_name);
    if (idx < 0)
        return NULL;
    for (i = 0; i < s->nbinds; i++)
        if ((int)s->binds[i].op == idx)
            return s->binds[i].fn;
    return NULL;
}

const SatHost gen_sat_host = { NULL, host_query, host_op };

bool sat_host_install(GenCtx *g) {
    if (!g || !g->tcx || !g->tc)
        return false;                 /* nothing installed, oracle included */
    if (!host_map)
        host_map = map_new_ptr();
    if (!host_map)
        return false;
    map_put(host_map, g->tc, g);
    tc_set_sat_host(g->tcx, &gen_sat_host);
    param_oracle_install(g);
    return true;
}

void sat_host_forget(GenCtx *g) {
    if (!g || !host_map)
        return;
    if (map_get(host_map, g->tc) == g)
        map_del(host_map, g->tc);
}
