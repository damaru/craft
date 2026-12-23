#include "sema/sugar.h"

#include <string.h>

#include "sema/hir.h"
#include "sema/tc.h"

/* typeck D13: the level-0 implementation host. It answers a query from the
   non-generic `implement` items of the unit under check and chains to the
   builtin Copy/Zeroable/Integer host for the prelude requirements. generics
   replaces this host with the real implementation tables through
   tc_set_sat_host; nothing here is generic, so an item argument that still
   carries a type parameter is simply not matched.

   A query carries the protocol declaration and the argument tuple: for
   `Deref` the first argument is the receiver and the rest are the output
   types the caller wants read back (autoderef passes a fresh variable). A
   implement item matches when its protocol is the same declaration and its
   argument list has the same length with every given argument equal to the
   item's argument; a given variable matches anything and is reported through
   out_args, which therefore carries the item's concrete argument types. */

typedef struct SatSimple {
    Tc *tc;
} SatSimple;

static SatResult simple_query(void *self, TyCtx *tctx, const void *req,
                              const Type *const *args, uint32_t n,
                              const Type *const **out_args,
                              const void **out_sat);

static const void *simple_op(void *self, TyCtx *tctx, const void *sat, Sym op);

static const SatHost simple_host = {
    NULL, simple_query, simple_op
};

/* The host is per Tc: the unit under check is reached through it, and a
   static host cannot bind one. Both records live in the type arena. */
const SatHost *sat_simple_host(Tc *tc) {
    SatSimple *s;
    SatHost *h;
    Arena *a;

    if (!tc || !tc->tctx)
        return &sat_builtin_host;
    if (tc->sat && tc->sat->query == simple_query)
        return tc->sat;
    a = tyctx_arena(tc->tctx);
    s = arena_alloc(a, sizeof *s);
    h = arena_alloc(a, sizeof *h);
    s->tc = tc;
    *h = simple_host;
    h->self = s;
    return h;
}

void sat_simple_install(Tc *tc) {
    if (tc)
        tc->sat = sat_simple_host(tc);
}

static bool has_flag(const Type *t, uint16_t f) {
    return t && (t->flags & f);
}

/* One item argument against one given argument: a given variable is an
   output position and matches anything; anything else must be the same type
   after regions are erased. `TF_HAS_VAR` is a structural flag that stays set
   on every type built from a variable, even after the variable is bound, so
   it cannot decide this test: only a variable itself (after pruning) is an
   output position. A compound argument that merely *mentions* a variable is
   an ordinary argument and must match by shape. */
static bool arg_matches(Tc *tc, const HirTy *ht, const Type *given,
                        const Type **out) {
    const Type *want = ty_elab(tc, (HirTy *)(void *)ht, TYOF_LOCAL);

    if (!want)
        return false;
    want = ty_prune(want);
    given = ty_prune(given);
    if (!want || !given)
        return false;
    if (given->kind == TY_VAR) {
        if (out)
            *out = want;
        return true;
    }
    if (!want->shape || !given->shape || want->shape != given->shape)
        return false;
    if (out)
        *out = want;
    return true;
}

static const HirDef *find_sat(Tc *tc, const void *req, const Type *const *args,
                              uint32_t n, const Type *const **out_args) {
    const HirDefs *items;
    Arena *a = tyctx_arena(tc->tctx);

    if (!tc->unit)
        return NULL;
    items = &tc->unit->items;
    for (uint32_t i = 0; i < items->n; i++) {
        const HirDef *d = items->v[i];
        const Type **outs;
        bool ok = true;

        if (!d || d->kind != DK_SATISFY || d->as.sat.req != (const HirDef *)req)
            continue;
        if (d->as.sat.args.n != n)
            continue;
        outs = n ? arena_alloc(a, n * sizeof *outs) : NULL;
        for (uint32_t k = 0; k < n && ok; k++) {
            if (!d->as.sat.args.v[k])
                ok = false;
            else
                ok = arg_matches(tc, d->as.sat.args.v[k], args[k],
                                 outs ? &outs[k] : NULL);
        }
        if (!ok)
            continue;
        if (out_args)
            *out_args = outs;
        return d;
    }
    return NULL;
}

static SatResult simple_query(void *self, TyCtx *tctx, const void *req,
                              const Type *const *args, uint32_t n,
                              const Type *const **out_args,
                              const void **out_sat) {
    SatSimple *s = self;
    Tc *tc = s ? s->tc : NULL;
    const Type *t;
    const HirDef *sat;
    SatResult br;

    if (out_args)
        *out_args = NULL;
    if (out_sat)
        *out_sat = NULL;
    if (!tc || !req || (n > 0 && (!args || !args[0])))
        return (tc && tctx) ? sat_builtin_host.query(NULL, tctx, req, args, n,
                                                     out_args, out_sat)
                            : SAT_NOMATCH;
    if (n == 0) {
        sat = find_sat(tc, req, args, 0, out_args);
        if (!sat)
            return SAT_NOMATCH;
        if (out_sat)
            *out_sat = sat;
        return SAT_MATCH;
    }
    t = ty_prune(args[0]);
    if (!t)
        return SAT_NOMATCH;
    if (has_flag(t, TF_HAS_ERR)) {
        if (out_args)
            *out_args = args;
        return SAT_MATCH;               /* error suppression */
    }
    /* Only a variable itself is undecided. `TF_HAS_VAR` is structural and
       stays set on every type built from a variable, so a type such as
       `Option(?0)` that has since been resolved would otherwise read as
       "not yet known" forever. */
    if (t->kind == TY_VAR)
        return SAT_STUCK;
    br = sat_builtin_host.query(NULL, tctx, req, args, n, out_args, out_sat);
    if (br != SAT_NOMATCH)
        return br;
    if (has_flag(t, TF_HAS_PARAM))
        return SAT_NOMATCH;
    sat = find_sat(tc, req, args, n, out_args);
    if (!sat)
        return SAT_NOMATCH;
    if (out_sat)
        *out_sat = sat;
    return SAT_MATCH;
}

static const void *simple_op(void *self, TyCtx *tctx, const void *sat, Sym op) {
    const HirDef *d = sat;
    (void)self;
    (void)tctx;

    if (!d || d->kind != DK_SATISFY)
        return NULL;
    for (uint32_t i = 0; i < d->as.sat.ops.n; i++)
        if (d->as.sat.ops.v[i] && d->as.sat.ops.v[i]->name == op)
            return d->as.sat.ops.v[i];
    return NULL;
}

/* The thin wrappers of the D01 seam: tc.h exposes only the raw SatHost
   pointer, and these two mirror what the consumers in sugar.h need. */
SatResult tc_sat_query(Tc *tc, const void *req, const Type *const *args,
                       uint32_t n, const Type *const **out_args,
                       const void **out_sat) {
    if (!tc || !tc->sat || !tc->sat->query) {
        if (out_args)
            *out_args = NULL;
        if (out_sat)
            *out_sat = NULL;
        return SAT_NOMATCH;
    }
    return tc->sat->query(tc->sat->self, tc->tctx, req, args, n, out_args,
                          out_sat);
}

const HirDef *tc_sat_op(Tc *tc, const void *sat, Sym op) {
    if (!tc || !tc->sat || !tc->sat->op)
        return NULL;
    return tc->sat->op(tc->sat->self, tc->tctx, sat, op);
}
