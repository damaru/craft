#include "sema/reqs.h"

/* M4a A15 / ISS-681: functional-dependency improvement (Requirement 22, rules.md H.2).

   A requirement declares output parameters with `out` (`requirement Iterator(I:
   type, out T: type)`).  Once the input (non-`out`) tuple is concrete, the
   `out` arguments are those of the unique satisfaction: `for x in it` needs no
   annotation of the item type, and a user requirement like `Graph(G, out Node,
   out Edge)` improves both outputs from G.  Any requirement may declare `out`
   parameters; there is no hardcoded list of names.

   The recursion through the candidate's `where` clause is essential, not a
   refinement.  The prelude's forwarding satisfaction

       satisfy(a: lifetime, I: type, T: type) Iterator(mut(a, I), T) where Iterator(I, T)

   matches `mut(a, Vec(X))` and leaves `T` bound only to the caller's unknown
   argument; the item type comes from `Iterator(X, T)` one step down the chain
   (Q185: `for x in ^v` goes `IntoIter(mut(a, Vec(T)), _)`, then `Iterator`, then
   the `Vec`'s own satisfaction).  A non-recursive improvement passes the simple
   `Iterator(I, ?T)` case and leaves the Q185 case unresolved.  Depth-limited so
   a malformed chain cannot loop.

   The answer is `true` only when an unknown argument actually became concrete:
   a unique candidate whose chain ends without an answer (the forwarding
   satisfaction with nothing under it) has not improved anything, and the caller
   should keep its own tuple. */

enum { IMPROVE_MAX_DEPTH = 8 };

static bool is_unknown(const Type *t) {
    const Type *p = ty_prune(t);

    return !p || p->kind == TY_VAR || (p->flags & TF_HAS_VAR) != 0;
}

static bool is_concrete(const Type *t) {
    return t && !is_unknown(t);
}

/* Fills out[i] for every still-unknown argument, from the unique matching
   candidate's arguments and then through that candidate's `where` chain.
   `changed` records whether anything was actually learned: a chain that ends
   without an answer leaves the tuple as it was, which is not an improvement. */
static bool improve_rec(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n,
                        const Type **out, int depth, bool *changed) {
    const Req *req = req_get(g, r);
    const Sat *found = NULL;
    Subst sb;
    SatList cands;
    uint32_t i, hits = 0;

    uint32_t nin = req ? req_nin(req) : 0, nout = req ? req_nout(req) : 0;

    (void)e;                              /* the environment answers first at dispatch, not here */
    if (!req || nout == 0 || nin == 0 || n != nin + nout)
        return false;
    if (depth > IMPROVE_MAX_DEPTH)
        return false;
    for (i = 0; i < nin; i++)
        if (!is_concrete(args[i]))
            return false;

    cands = sattab_candidates(g, r, args[0]);
    for (i = 0; i < cands.n; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);
        Subst m;

        if (!s || s->nargs != n)
            continue;
        subst_init(&m, g->ar);
        {
            uint32_t j;

            for (j = 0; j < n; j++)
                if (!ty_match(g->tc, s->args[j], args[j], s->def, &m))
                    break;
            if (j < n)
                continue;
        }
        if (hits == 0) {
            found = s;
            sb = m;
        }
        hits++;
    }
    if (hits != 1 || !found)
        return false;                     /* none or several: no improvement */

    /* A parameter of the candidate that the match left unbound stands for the
       argument we are trying to learn.  Give it a fresh inference variable so
       that the recursive step treats it as unknown (a rigid parameter of
       another owner would only ever match itself) and so that the substituted
       `where` arguments below are concrete-or-variable throughout. */
    for (i = 0; i < found->gen.nparams; i++) {
        TyArg v;

        if (found->gen.params[i].kind != GP_TYPE || subst_get(&sb, found->def, i))
            continue;
        v.k = TA_TYPE;
        v.ty = ty_var(g->tc, VK_GENERAL, found->at, false);
        v.rg = NULL;
        v.term = NULL;
        subst_bind(&sb, found->def, i, v);
    }

    /* The candidate's own arguments, with its parameters substituted. */
    for (i = 0; i < n; i++) {
        const Type *c = found->args[i] ? ty_apply(g->tc, found->args[i], &sb) : NULL;

        if (is_unknown(out[i]) && is_concrete(c)) {
            out[i] = c;
            *changed = true;
        }
    }

    /* An argument the candidate binds only through its `where` clause. */
    for (i = 0; i < found->gen.nwhere; i++) {
        const Pred *p = &found->gen.where[i];
        const Type **pargs;
        const Type **tmp;
        uint32_t j;

        if (p->req != r || p->nargs != n)
            continue;
        pargs = arena_alloc(g->ar, (size_t)n * sizeof *pargs);
        for (j = 0; j < n; j++)
            pargs[j] = p->args[j] ? ty_apply(g->tc, p->args[j], &sb) : NULL;
        {
            bool ok = true;

            for (j = 0; j < nin; j++)
                if (!is_concrete(pargs[j]))
                    ok = false;
            if (!ok)
                continue;
        }
        tmp = arena_alloc(g->ar, (size_t)n * sizeof *tmp);
        for (j = 0; j < n; j++)
            tmp[j] = args[j];
        if (!improve_rec(g, e, p->req, pargs, n, tmp, depth + 1, changed))
            continue;
        for (j = 0; j < n; j++)
            if (is_unknown(out[j]) && is_concrete(tmp[j])) {
                out[j] = tmp[j];
                *changed = true;
            }
    }
    return true;
}

bool req_improve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n,
                 const Type ***out_args) {
    const Type **out;
    uint32_t i;
    bool changed = false;

    *out_args = NULL;
    if (!g || !args || n == 0)
        return false;
    out = arena_alloc(g->ar, (size_t)n * sizeof *out);
    for (i = 0; i < n; i++)
        out[i] = args[i];
    if (!improve_rec(g, e, r, args, n, out, 0, &changed) || !changed)
        return false;
    *out_args = out;
    return true;
}
