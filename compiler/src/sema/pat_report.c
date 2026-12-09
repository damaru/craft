#include "sema/pat_int.h"

/* The report layer over the A12 pattern engine.
 *
 * pat_matrix.c decides usefulness, exhaustiveness and witnesses over a
 * pattern matrix.  This file supplies the policy around it:
 *
 *   - coverage is taken over unguarded arms only (the engine drops guarded
 *     rows); a default keyword arm and a top-level wildcard are one
 *     all-wildcard row;
 *   - or-patterns are expanded by the engine, both in matrix rows and in a
 *     candidate arm;
 *   - a default/`_` arm that cannot match anything left by the earlier
 *     unguarded arms is E303 (default_redundant);
 *   - every other unreachable arm is recorded in `unreachable` for the M5
 *     unreachable_code lint;
 *   - a foreign enum declared `pragma(non_exhaustive)` needs a catch-all
 *     even when all of its current variants are listed (E322).
 *
 * E302's missing-case text comes straight from the engine's witnesses. */

static const Type *scrut_peel(const Type *t) {
    t = t ? ty_prune(t) : NULL;
    while (t) {
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
            t = ty_prune(t->elem);
            break;
        default:
            return t;
        }
    }
    return NULL;
}

/* A pattern that matches every value of the scrutinee, including a wildcard
   hidden in an or-pattern.  Only such arms carry the E303 warning. */
static bool catch_all(const DPat *p) {
    if (!p || p->k == DP_WILD)
        return true;
    if (p->k == DP_OR) {
        for (uint32_t i = 0; i < p->nsub; i++)
            if (catch_all(p->sub[i]))
                return true;
    }
    return false;
}

static bool arm_catch_all(const DArm *arm) {
    return arm->is_default || catch_all(arm->pat);
}

static bool has_catch_all(const DArm *arms, uint32_t narms) {
    for (uint32_t i = 0; i < narms; i++)
        if (!arms[i].guarded && arm_catch_all(&arms[i]))
            return true;
    return false;
}

static bool foreign_nonexh(TyCtx *tc, const Type *scrut, const void *cur_unit) {
    const TyHost *h = tyctx_host(tc);
    const Type *t = scrut_peel(scrut);

    if (!h || !h->flags || !t || t->kind != TY_ADT || !t->decl)
        return false;
    return (h->flags(h->self, t->decl, cur_unit) & ADF_NONEXH_OUTSIDE) != 0;
}

PatResult pat_analyze(TyCtx *tc, const Interner *names, const void *cur_unit,
                      const DArm *arms, uint32_t narms, const Type *scrut) {
    PatResult r = {0};
    Arena *a = tyctx_arena(tc);
    uint32_t *un = narms ? arena_alloc(a, (size_t)narms * sizeof *un) : NULL;
    uint32_t nun = 0;

    (void)names;

    r.exhaustive = pat_matrix_exhaustive(tc, arms, narms, scrut);

    for (uint32_t i = 0; i < narms; i++) {
        if (pat_matrix_arm_useful(tc, arms, narms, scrut, i))
            continue;
        if (arm_catch_all(&arms[i]))
            r.default_redundant = true;
        else
            un[nun++] = i;
    }
    r.nunreachable = nun;
    r.unreachable = nun ? un : NULL;

    if (!r.exhaustive) {
        const char **missing = NULL;

        r.nmissing = pat_matrix_missing(tc, arms, narms, scrut, &missing);
        r.missing = missing;
    }

    r.nonexh_needs_default = foreign_nonexh(tc, scrut, cur_unit) &&
                             !has_catch_all(arms, narms);
    return r;
}
