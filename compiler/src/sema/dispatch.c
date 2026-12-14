#include <string.h>

#include "sema/reqs.h"

/* M4a A18: dispatch (rules.md H.4, language Q185, Requirement 12).

   H.4 has four steps: substitute the call's arguments, find the satisfaction
   whose tuple one-way matches them, check that candidate's `where` clause
   recursively, and (M6) call the operation it names.  This file is steps 2 and
   3, plus the two answers that are not satisfactions at all:

     - the environment, for a tuple that mentions a type parameter: inside
       `fn f(T: type) where PartialEq(T)` the only ground for `PartialEq(T)` is
       the assumption (Requirement 13, language §9.8).  A satisfaction can never
       answer for an abstract tuple - a headless `satisfy(U: type) R(U)` would
       match, and that is exactly the wrong answer;
     - the compiler's own answers (req_builtin), for Copy, Zeroable, Integer,
       a plain enum's PartialEq/Eq and Send/Sync.

   There is no fallback and no specialisation: the first matching candidate is
   the answer, and if its `where` clause fails that is RES_WHERE_FAILED, not a
   second attempt.  The one exception is RM_QUERY (§8.5, Q185), the
   "satisfies `Iterator`" test of the iterator `for`, where a failed `where`
   clause means "not satisfied" and lets the loop fall through to `IntoIter`.

   A resolution that re-enters a tuple it is already checking is a cycle
   (Requirement 12) and is reported with the chain of predicates. */

enum { DISPATCH_MAX_DEPTH = 32 };

typedef struct DPath {
    Pred pred;                        /* the `where` predicate being resolved */
    ReqId req;
    const Type *const *args; uint32_t n;
} DPath;

typedef struct DState {
    GenCtx *g;
    const Env *e;
    ResMode mode;
    DPath path[DISPATCH_MAX_DEPTH];
    uint32_t depth;
} DState;

static bool same_args(const Type *const *a, uint32_t na, const Type *const *b, uint32_t nb) {
    uint32_t i;

    if (na != nb)
        return false;
    for (i = 0; i < na; i++) {
        const Type *x = a[i], *y = b[i];

        if (x == y)
            continue;
        if (!x || !y || ty_erase(x) != ty_erase(y))
            return false;
    }
    return true;
}

static bool any_unknown(const Type *const *args, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        const Type *t = ty_prune(args[i]);

        if (!t || t->kind == TY_VAR || (t->flags & TF_HAS_VAR))
            return true;
    }
    return false;
}

static bool any_param(const Type *const *args, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        const Type *t = ty_prune(args[i]);

        if (t && (t->flags & TF_HAS_PARAM))
            return true;
    }
    return false;
}

static Pred *chain_copy(DState *st, uint32_t n) {
    Pred *out;
    uint32_t i;

    if (!n)
        return NULL;
    out = arena_alloc(st->g->ar, (size_t)n * sizeof *out);
    for (i = 0; i < n; i++)
        out[i] = st->path[i].pred;
    return out;
}

static void resolve_in(DState *st, ReqId r, const Type *const *args, uint32_t n,
                       const Pred *via, Resolution *out);

/* The matched candidate's `where` clause, recursively (H.4 step 3).  Returns
   true when every predicate holds; `out` describes the failure otherwise. */
static bool check_where(DState *st, const Sat *s, const Subst *sb, Resolution *out) {
    uint32_t i, j;

    for (i = 0; i < s->gen.nwhere; i++) {
        const Pred *p = &s->gen.where[i];
        Pred np;
        const Type **na = NULL;
        Resolution inner;
        bool ok;

        np.req = p->req;
        np.nargs = p->nargs;
        np.at = p->at;
        if (p->nargs) {
            na = arena_alloc(st->g->ar, (size_t)p->nargs * sizeof *na);
            for (j = 0; j < p->nargs; j++)
                na[j] = p->args[j] ? ty_apply(st->g->tc, p->args[j], sb) : NULL;
        }
        np.args = na;

        if (st->depth >= DISPATCH_MAX_DEPTH) {
            out->kind = RES_NONE;
            return false;
        }
        st->path[st->depth].pred = np;
        st->path[st->depth].req = np.req;
        st->path[st->depth].args = np.args;
        st->path[st->depth].n = np.nargs;
        st->depth++;

        resolve_in(st, np.req, np.args, np.nargs, &np, &inner);

        ok = inner.kind == RES_FOUND || inner.kind == RES_ASSUMED || inner.kind == RES_BUILTIN;
        if (ok) {
            st->depth--;
            continue;
        }
        out->nchain = st->depth;
        out->chain = chain_copy(st, st->depth);
        st->depth--;
        if (st->mode == RM_QUERY && inner.kind == RES_WHERE_FAILED) {
            /* §8.5/Q185: the query asks whether Iterator holds; a candidate whose
               `where` fails counts as no, and the loop tries IntoIter. */
            out->kind = RES_NONE;
            return false;
        }
        if (inner.kind == RES_NONE || inner.kind == RES_WHERE_FAILED) {
            out->kind = RES_WHERE_FAILED;
            out->sat = s;
            out->failed = (inner.kind == RES_NONE) ? np : inner.failed;
        } else {
            out->kind = inner.kind;          /* CYCLE, STUCK */
            out->failed = inner.kind == RES_CYCLE ? inner.failed : np;
        }
        return false;
    }
    return true;
}

static void resolve_in(DState *st, ReqId r, const Type *const *args, uint32_t n,
                       const Pred *via, Resolution *out) {
    GenCtx *g = st->g;
    const Sat *found = NULL;
    Subst match;
    SatList cands;
    uint32_t i, hits = 0;

    memset(out, 0, sizeof *out);
    out->kind = RES_NONE;
    subst_init(&match, g->ar);

    /* A tuple already being resolved is a cycle (Requirement 12). */
    for (i = 0; i < st->depth; i++)
        if (st->path[i].req == r && same_args(st->path[i].args, st->path[i].n, args, n)) {
            out->kind = RES_CYCLE;
            out->failed.req = r;
            out->failed.args = (const Type **)args;
            out->failed.nargs = n;
            out->failed.at = via ? via->at : (Pos){ 0, 0 };
            out->nchain = st->depth;
            out->chain = chain_copy(st, st->depth);
            return;
        }

    /* An unsolved inference variable decides nothing yet (Requirement 20). */
    if (any_unknown(args, n)) {
        out->kind = RES_STUCK;
        return;
    }

    /* An abstract tuple is answered by the environment, never by the table. */
    if (any_param(args, n)) {
        out->kind = env_has(g, st->e, r, args, n) ? RES_ASSUMED : RES_NONE;
        return;
    }

    /* The compiler's own answers come first: they cannot be written in a unit
       (coh_add refuses), so no table entry competes with them. */
    {
        PreludeReq k = req_prelude_of(g, r);

        if (k != PR__COUNT && n > 0 && req_builtin(g, st->e, k, args[0])) {
            out->kind = RES_BUILTIN;
            return;
        }
    }

    /* One-way match against the candidates of the first argument's bucket and
       the headless bucket (H.4 step 2, Requirement 12). */
    cands = sattab_candidates(g, r, n ? args[0] : NULL);
    for (i = 0; i < cands.n; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);
        Subst m;
        uint32_t j;

        if (!s || s->nargs != n)
            continue;
        subst_init(&m, g->ar);
        for (j = 0; j < n; j++)
            if (!ty_match(g->tc, s->args[j], args[j], s->def, &m))
                break;
        if (j < n)
            continue;
        if (hits == 0) {
            found = s;
            match = m;
        }
        hits++;
    }
    if (!found) {
        out->kind = RES_NONE;
        return;
    }

    if (!check_where(st, found, &match, out))
        return;

    out->kind = RES_FOUND;
    out->sat = found;
    out->sb = match;
}

Resolution req_resolve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n,
                       ResMode mode) {
    DState st;
    Resolution res;

    memset(&st, 0, sizeof st);
    st.g = g;
    st.e = e;
    st.mode = mode;
    if (!g || !r) {
        memset(&res, 0, sizeof res);
        res.kind = RES_NONE;
        return res;
    }
    resolve_in(&st, r, args, n, NULL, &res);
    return res;
}

bool req_holds(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n) {
    Resolution res = req_resolve(g, e, r, args, n, RM_STRICT);

    return res.kind == RES_FOUND || res.kind == RES_ASSUMED || res.kind == RES_BUILTIN;
}
