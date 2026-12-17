/* M5c c15: alpha equality of callable signatures
 * (spec/borrow-checker.md §10.6, Q154; compiler/docs/sir.md "Region
 * inference").
 *
 * `sig_alpha_equal` compares two elided signatures up to a renaming of their
 * lifetime parameters.  It is the M5 half of Q154: a satisfaction's bound
 * function and the requirement operation it binds must be equal after the
 * elision of both (the non-lifetime `shape` equality and the region-kind
 * direction checks are done before this comparison), and only the names of
 * the lifetime parameters may differ.
 *
 * The comparison is exact, not a subsumption:
 *   - the receiver mode, parameter count and the `diverges`/`unsafe` flags
 *     must match; the number of lifetime parameters must match (a bijection
 *     between them is required);
 *   - every canonical slot of every parameter and of the result must have
 *     the same kind and position: `static` only matches `static`, a type
 *     parameter slot only matches the same type-parameter index, and two
 *     lifetime slots require a consistent one-to-one mapping between their
 *     lifetime indices;
 *   - the declared and implied outlives bounds must be the same relation
 *     under that mapping.  A bound present in one signature only, or a
 *     relation that holds only by subsumption (`static` in place of a named
 *     lifetime, or an extra bound), is rejected.
 *
 * Lifetime names (`SirSig.life_name`) are not inspected: alpha equality is
 * independent of spelling.  Slots and bounds with an out-of-range index make
 * the signatures unequal.  NULL arguments are unequal. */

#include <stdlib.h>
#include <string.h>

#include "check/sig.h"

typedef struct AlphaMap {
    uint32_t n;
    uint32_t *a2b;
    uint32_t *b2a;
} AlphaMap;

static uint32_t amap_get(const AlphaMap *m, uint32_t a) {
    if (!m || a >= m->n)
        return UINT32_MAX;
    return m->a2b[a];
}

static uint32_t amap_inv(const AlphaMap *m, uint32_t b) {
    if (!m || b >= m->n)
        return UINT32_MAX;
    return m->b2a[b];
}

static bool amap_bind(AlphaMap *m, uint32_t a, uint32_t b) {
    if (!m || a >= m->n || b >= m->n)
        return false;
    if (m->a2b[a] != UINT32_MAX || m->b2a[b] != UINT32_MAX)
        return false;
    m->a2b[a] = b;
    m->b2a[b] = a;
    return true;
}

static void amap_unbind(AlphaMap *m, uint32_t a, uint32_t b) {
    if (!m || a >= m->n || b >= m->n)
        return;
    m->a2b[a] = UINT32_MAX;
    m->b2a[b] = UINT32_MAX;
}

/* Bind A's lifetime to B's at slot position, checking consistency with the
 * mapping established so far. */
static bool amap_slot_life(AlphaMap *m, uint32_t a, uint32_t b) {
    uint32_t eb, ea;

    if (!m || a >= m->n || b >= m->n)
        return false;
    eb = m->a2b[a];
    ea = m->b2a[b];
    if (eb == UINT32_MAX && ea == UINT32_MAX)
        return amap_bind(m, a, b);
    return eb == b && ea == a;
}

static bool slots_equal(const SigSlots *sa, const SigSlots *sb, AlphaMap *m) {
    uint32_t na = sa ? sa->n : 0, nb = sb ? sb->n : 0, i;

    if (na != nb)
        return false;
    if (na && (!sa->s || !sb->s))
        return false;
    for (i = 0; i < na; i++) {
        const SigSlot *x = &sa->s[i];
        const SigSlot *y = &sb->s[i];

        if (x->kind != y->kind)
            return false;
        switch (x->kind) {
        case SG_STATIC:
            break;
        case SG_TPARAM:
            if (x->idx != y->idx)
                return false;
            break;
        case SG_LIFE:
            if (!amap_slot_life(m, x->idx, y->idx))
                return false;
            break;
        default:
            return false;
        }
    }
    return true;
}

static bool bound_has(const SigBound *v, uint32_t n, uint32_t lo, uint32_t sh) {
    uint32_t i;

    for (i = 0; i < n; i++)
        if (v[i].longer == lo && v[i].shorter == sh)
            return true;
    return false;
}

/* Every bound of one set must be in the other under the complete mapping,
 * and vice versa.  Out-of-range indices make the comparison fail. */
static bool bound_set_holds(const SigBound *a, uint32_t na,
                            const SigBound *b, uint32_t nb,
                            const AlphaMap *m) {
    uint32_t i;

    if ((na && !a) || (nb && !b))
        return false;
    for (i = 0; i < na; i++) {
        uint32_t lo = amap_get(m, a[i].longer);
        uint32_t sh = amap_get(m, a[i].shorter);

        if (lo == UINT32_MAX || sh == UINT32_MAX)
            return false;
        if (!bound_has(b, nb, lo, sh))
            return false;
    }
    for (i = 0; i < nb; i++) {
        uint32_t lo = amap_inv(m, b[i].longer);
        uint32_t sh = amap_inv(m, b[i].shorter);

        if (lo == UINT32_MAX || sh == UINT32_MAX)
            return false;
        if (!bound_has(a, na, lo, sh))
            return false;
    }
    return true;
}

static bool sig_bounds_hold(const SirSig *a, const SirSig *b, const AlphaMap *m) {
    return bound_set_holds(a->bound, a->nbound, b->bound, b->nbound, m) &&
           bound_set_holds(a->implied, a->nimplied, b->implied, b->nimplied, m);
}

/* True when lifetime X of A appears in one of A's declared or implied
 * bounds. */
static bool life_in_bounds(const SirSig *s, uint32_t x) {
    uint32_t i;

    for (i = 0; i < s->nbound; i++)
        if (s->bound[i].longer == x || s->bound[i].shorter == x)
            return true;
    for (i = 0; i < s->nimplied; i++)
        if (s->implied[i].longer == x || s->implied[i].shorter == x)
            return true;
    return false;
}

static bool all_bound_indices_valid(const SirSig *s) {
    uint32_t i;

    if ((s->nbound && !s->bound) || (s->nimplied && !s->implied))
        return false;
    for (i = 0; i < s->nbound; i++)
        if (s->bound[i].longer >= s->nlife || s->bound[i].shorter >= s->nlife)
            return false;
    for (i = 0; i < s->nimplied; i++)
        if (s->implied[i].longer >= s->nlife || s->implied[i].shorter >= s->nlife)
            return false;
    return true;
}

/* Assign the remaining unmapped A lifetimes that occur in bounds, trying
 * every still-unmapped B lifetime.  RDEPTH bounds the work on pathological
 * signatures; in practice at most a couple of lifetimes are not fixed by a
 * type slot. */
static bool amap_search(const SirSig *a, const SirSig *b, AlphaMap *m,
                       const uint32_t *rem, uint32_t nrem, uint32_t depth) {
    uint32_t bi;

    if (depth >= nrem)
        return sig_bounds_hold(a, b, m);
    for (bi = 0; bi < m->n; bi++) {
        if (m->b2a[bi] != UINT32_MAX)
            continue;
        if (!amap_bind(m, rem[depth], bi))
            continue;
        if (amap_search(a, b, m, rem, nrem, depth + 1u))
            return true;
        amap_unbind(m, rem[depth], bi);
    }
    return false;
}

bool sig_alpha_equal(const SirSig *a, const SirSig *b) {
    AlphaMap m;
    uint32_t i, nrem = 0, *rem = NULL;
    bool ok = false;

    if (!a || !b)
        return false;
    if (a->recv != b->recv || a->diverges != b->diverges ||
        a->is_unsafe != b->is_unsafe || a->nparam != b->nparam ||
        a->nlife != b->nlife)
        return false;
    if (!all_bound_indices_valid(a) || !all_bound_indices_valid(b))
        return false;
    memset(&m, 0, sizeof m);
    m.n = a->nlife;
    if (m.n) {
        m.a2b = (uint32_t *)xmalloc((size_t)m.n * sizeof *m.a2b);
        m.b2a = (uint32_t *)xmalloc((size_t)m.n * sizeof *m.b2a);
        for (i = 0; i < m.n; i++) {
            m.a2b[i] = UINT32_MAX;
            m.b2a[i] = UINT32_MAX;
        }
    }

    for (i = 0; i < a->nparam; i++) {
        SigSlots empty = { 0, NULL };
        const SigSlots *pa = a->pslots ? &a->pslots[i] : &empty;
        const SigSlots *pb = b->pslots ? &b->pslots[i] : &empty;

        if (!slots_equal(pa, pb, &m))
            goto done;
    }
    if (!slots_equal(&a->rslots, &b->rslots, &m))
        goto done;

    if (sig_bounds_hold(a, b, &m)) {
        ok = true;
        goto done;
    }

    /* Lifetimes that appear only in declared bounds (not in a type slot)
     * still need a consistent renaming.  Search over them; a signature with
     * more than a handful is treated conservatively as unequal. */
    if (m.n) {
        rem = (uint32_t *)xmalloc((size_t)m.n * sizeof *rem);
        for (i = 0; i < m.n; i++)
            if (m.a2b[i] == UINT32_MAX && life_in_bounds(a, i))
                rem[nrem++] = i;
    }
    if (nrem == 0) {
        /* No lifetime left to rename; only an inconsistent bound set. */
        ok = sig_bounds_hold(a, b, &m);
    } else if (nrem <= 8u) {
        ok = amap_search(a, b, &m, rem, nrem, 0);
    } else {
        /* Too many free lifetime variables to search: pair them in index
         * order and verify, which accepts every signature whose lifetimes
         * are fixed by slots or whose remaining order agrees. */
        uint32_t j;

        for (i = 0; i < nrem; i++) {
            uint32_t bi = UINT32_MAX;

            for (j = 0; j < m.n; j++) {
                if (m.b2a[j] == UINT32_MAX) {
                    bi = j;
                    break;
                }
            }
            if (bi == UINT32_MAX || !amap_bind(&m, rem[i], bi))
                break;
        }
        if (i == nrem)
            ok = sig_bounds_hold(a, b, &m);
    }

done:
    free(rem);
    free(m.a2b);
    free(m.b2a);
    return ok;
}
