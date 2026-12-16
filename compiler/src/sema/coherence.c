#include <string.h>

#include "sema/reqs.h"

/* M4a A17: coherence (rules.md H.2, language Q95/Q97/Q139, Requirement 8).

   Two satisfactions of one requirement *overlap* when their argument tuples
   unify after the parameters of each are renamed apart; `where` clauses are
   ignored and so is every lifetime (a lifetime never distinguishes two
   satisfactions).  Renaming apart is free because a parameter is keyed by
   `(decl, index)` (Key decision 2): the two satisfactions have different
   owners, so `unif_args` treats both sets as variables and nothing can be
   captured.  For a determining requirement (`Iterator`, `IntoIter`, `Deref`,
   `DerefMut`, `AsSlice`, `AsSliceMut`, or any user requirement with `out`
   parameters, ISS-681) only the input arguments - the leading `req_nin()`
   parameters - are compared, whatever the `out` arguments are: two
   satisfactions whose input tuples unify overlap even when their `out` types
   differ.

   A wrapped form and the unwrapped form never unify (different outer
   constructors), so `R(Vec(T))` and `R(ref(a, Vec(T)))` are not an overlap.

   A value argument can make the answer *possible* rather than certain: a
   CONST_NEUTRAL term has no known normal form, so `R([n+1]i32)` and
   `R([3]i32)` are not equal (the strict unifier is right) but they overlap
   when `n = 2`.  H.2 wants that possible overlap reported rather than assumed
   away, so `sat_overlap_ex` has three answers and `coh_add`/`coh_check_all`
   report the possible one as E506 with "may overlap" (G.5.2/G.5.3).

   `coh_add` is the per-unit check of Requirement 8: placement first (H.3),
   then the compiler-provided names (Requirement 10), then overlap against the
   satisfactions already in the table - the bucket of the new satisfaction's
   first argument plus the headless bucket, or, when the new first argument has
   no head at all, every bucket of the requirement in insertion order, which is
   the order M4b loads interfaces (imports before the unit's own). */

/* Which PreludeReq pair is "the range-index view satisfied twice" (Q139). */
static bool is_view_pair(PreludeReq a, PreludeReq b) {
    return (a == PR_AS_SLICE && b == PR_AS_STR) || (a == PR_AS_STR && b == PR_AS_SLICE);
}

/* Is this satisfaction's first argument in the WILD bucket (no head even after
   stripping wrappers)?  Then coherence must look at every bucket. */
static bool first_is_wild(GenCtx *g, const Sat *s) {
    const Type *t = s->nargs ? s->args[0] : NULL;
    uint32_t flags = 0;
    const TyHost *h;

    if (!t)
        return true;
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
        return true;
    h = tyctx_host(g->tc);
    if (!h || !h->flags)
        return true;
    flags = h->flags(h->self, t->decl, NULL);
    return !(flags & (ADF_STRUCT | ADF_ENUM));
}

/* The unified tuple of `a`'s arguments under the unifier (a's view is as good
   as b's: they agree on every position). */
static const Type **unified(GenCtx *g, Unifier *u, const Sat *a, uint32_t n) {
    const Type **out = arena_alloc(g->ar, (size_t)(n ? n : 1) * sizeof *out);
    uint32_t i;

    for (i = 0; i < n; i++)
        out[i] = a->args[i] ? unif_apply(u, g->tc, a->args[i]) : NULL;
    return out;
}

/* Compare the leading `n` positions.  True when the two can overlap; `possible`
   records that the overlap rests on a CONST_NEUTRAL term rather than on
   equality (H.2, G.5.2/G.5.3).  The strict unifier stays the answer for
   equality: a neutral term and a closed one are not equal, but they may be for
   some normal form of the neutral term, so the same walk is repeated in its
   soft mode. */
static bool overlap_positions(GenCtx *g, Unifier *u, const Sat *a, const Sat *b, uint32_t n,
                              bool *possible) {
    if (!unif_args(u, g->tc, a->def, b->def, a->args, b->args, n)) {
        if (!unif_args_possible(u, g->tc, a->def, b->def, a->args, b->args, n))
            return false;
        if (possible)
            *possible = true;
    } else if (possible && unif_neutral_seen(u)) {
        /* Two distinct neutral terms are assumed to unify (G.5.2): the rule
           makes them an overlap, but it is one the normal forms could still
           contradict, so the report says so. */
        *possible = true;
    }
    return true;
}

Overlap sat_overlap_ex(GenCtx *g, const Sat *a, const Sat *b, const Type ***tuple) {
    const Req *req;
    uint32_t n, ndet, i;
    Unifier *u;
    bool possible = false;

    if (tuple)
        *tuple = NULL;
    if (!g || !a || !b)
        return OVERLAP_NONE;

    if (a->req != b->req) {
        /* The one cross-requirement rule (Q139): `AsSlice` and `AsStr` are both
           determining on their first argument, and a type that satisfies both
           has two views for range indexing. */
        PreludeReq ka = req_prelude_of(g, a->req), kb = req_prelude_of(g, b->req);

        if (!is_view_pair(ka, kb) || !a->nargs || !b->nargs)
            return OVERLAP_NONE;
        u = unif_new(g->ar);
        if (!overlap_positions(g, u, a, b, 1, &possible))
            return OVERLAP_NONE;
        if (tuple)
            *tuple = unified(g, u, a, 1);
        return possible ? OVERLAP_POSSIBLE : OVERLAP_YES;
    }

    req = req_get(g, a->req);
    if (!req || a->nargs != b->nargs)
        return OVERLAP_NONE;
    n = a->nargs;
    ndet = req_nout(req) ? req_nin(req) : 0;
    if (ndet > n)
        ndet = n;
    u = unif_new(g->ar);
    if (!overlap_positions(g, u, a, b, ndet ? ndet : n, &possible))
        return OVERLAP_NONE;
    if (tuple) {
        const Type **t = arena_alloc(g->ar, (size_t)(n ? n : 1) * sizeof *t);

        for (i = 0; i < n; i++) {
            /* Only the compared positions are bound; the rest stay as written
               in `a`, which is what the diagnostic should show. */
            t[i] = a->args[i] ? unif_apply(u, g->tc, a->args[i]) : NULL;
        }
        *tuple = t;
    }
    return possible ? OVERLAP_POSSIBLE : OVERLAP_YES;
}

bool sat_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type ***tuple) {
    return sat_overlap_ex(g, a, b, tuple) == OVERLAP_YES;
}

static uint32_t check_overlap_against(GenCtx *g, const Sat *s, const SatId *ids, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        const Sat *other = sat_get(g, ids[i]);
        const Type **tup = NULL;

        if (!other || other->def == s->def)
            continue;
        Overlap ov = sat_overlap_ex(g, other, s, &tup);

        if (ov == OVERLAP_NONE)
            continue;
        {
            PreludeReq ka = req_prelude_of(g, other->req), kb = req_prelude_of(g, s->req);

            if (other->req != s->req && is_view_pair(ka, kb))
                return ov == OVERLAP_POSSIBLE
                    ? diag_possible_overlap(g, other, s, tup, 1)
                    : diag_view_twice(g, other, s, tup, 1);
            return ov == OVERLAP_POSSIBLE
                ? diag_possible_overlap(g, other, s, tup, tup ? other->nargs : 0)
                : diag_overlap(g, other, s, tup, tup ? other->nargs : 0);
        }
    }
    return 0;
}

uint32_t coh_add(GenCtx *g, const Sat *s) {
    const Req *req;
    PreludeReq k;
    SatList cands;
    uint32_t errs = 0;

    if (!g || !s)
        return 0;
    req = req_get(g, s->req);
    if (!req) {
        /* An unregistered requirement cannot be placed or made coherent; M4b
           reports it when the unit is collected. */
        sattab_add(g, s);
        return 0;
    }

    if (orphan_place(g, s) != PLACE_OK)
        return diag_placement(g, s);

    k = req_prelude_of(g, s->req);
    /* Copy, Zeroable, Integer and a plain enum's PartialEq/Eq are the
       compiler's own answers; a user satisfaction would overlap them
       (Requirement 10, decision R3-2). */
    if (k != PR__COUNT && req_builtin_domain(g, k, s->nargs ? s->args[0] : NULL))
        return diag_provided(g, s,
                             "the compiler provides this answer for every type it "
                             "applies to, so no `satisfy` may be written for it");
    /* Send and Sync are structural; only `unsafe satisfy` adds to the table
       (concurrency.md §3 "Who may satisfy them"). */
    if ((req->flags & RQ_STRUCTURAL) && !s->is_unsafe)
        return diag_provided(g, s,
                             "thread safety is answered structurally; write `unsafe "
                             "satisfy` to assert it for a type the table cannot prove");

    if (first_is_wild(g, s)) {
        cands = sattab_of_req(g, s->req);
    } else {
        cands = sattab_candidates(g, s->req, s->args[0]);
    }
    errs += check_overlap_against(g, s, cands.ids, cands.n);
    if (errs)
        return errs;

    /* Q139's pair is checked across requirements too: a type that satisfies
       AsSlice above and AsStr here (or the other way round). */
    if (k == PR_AS_SLICE || k == PR_AS_STR) {
        PreludeReq other = k == PR_AS_SLICE ? PR_AS_STR : PR_AS_SLICE;
        ReqId ro = req_known(g, other);

        if (ro) {
            SatList os = sattab_of_req(g, ro);

            errs += check_overlap_against(g, s, os.ids, os.n);
            if (errs)
                return errs;
        }
    }

    sattab_add(g, s);
    return 0;
}

uint32_t coh_check_all(GenCtx *g) {
    uint32_t errs = 0, i, j, nreq;

    if (!g)
        return 0;
    nreq = req_count(g);
    for (i = 1; i <= nreq; i++) {
        SatList l = sattab_of_req(g, i);

        for (j = 0; j < l.n; j++) {
            const Sat *a = sat_get(g, l.ids[j]);
            uint32_t m;

            for (m = j + 1; m < l.n; m++) {
                const Sat *b = sat_get(g, l.ids[m]);
                const Type **tup = NULL;
                Overlap ov;

                if (!a || !b)
                    continue;
                ov = sat_overlap_ex(g, a, b, &tup);
                if (ov == OVERLAP_POSSIBLE)
                    errs += diag_possible_overlap(g, a, b, tup, a->nargs);
                else if (ov == OVERLAP_YES)
                    errs += diag_overlap(g, a, b, tup, a->nargs);
            }
        }
    }
    /* Q139 across requirements: AsSlice and AsStr. */
    if (req_known(g, PR_AS_SLICE) && req_known(g, PR_AS_STR)) {
        SatList as = sattab_of_req(g, req_known(g, PR_AS_SLICE));
        SatList st = sattab_of_req(g, req_known(g, PR_AS_STR));
        uint32_t a, b;

        for (a = 0; a < as.n; a++) {
            const Sat *x = sat_get(g, as.ids[a]);

            for (b = 0; b < st.n; b++) {
                const Sat *y = sat_get(g, st.ids[b]);
                const Type **tup = NULL;
                Overlap ov;

                if (!x || !y)
                    continue;
                ov = sat_overlap_ex(g, x, y, &tup);
                if (ov == OVERLAP_POSSIBLE)
                    errs += diag_possible_overlap(g, x, y, tup, 1);
                else if (ov == OVERLAP_YES)
                    errs += diag_view_twice(g, x, y, tup, 1);
            }
        }
    }
    return errs;
}
