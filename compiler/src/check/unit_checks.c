/* borrowck e22: unit-level checks
 * (spec/borrow-checker.md §10.9, §10.6; spec/concurrency.md §3;
 * spec/generics.md §4; compiler/docs/sir.md "Globals, GC and Send/Sync").
 *
 * `unit_checks` runs after the generics stage's generics stage and before/alongside the
 * per-body checker (check.h's `check_unit`). It checks:
 *
 *   E304 every non-foreign top-level `const` has a `Sync` type: a top-level
 *         constant is visible to every task, so safe shared state requires
 *         `Sync` (concurrency.md §3, borrow-checker.md §10.9);
 *
 *   E300 the lifetime half of Q154 for every implementation of the unit:
 *         each recorded `(substituted operation signature, bound function)`
 *         pair (`sat_pairs`) is elided by `sig_elide` on both sides and the
 *         bound function must be a lifetime subtype of the operation
 *         (spec/generics.md §4, amended by). `sig_alpha_equal` is
 *         the exact-renaming fast path; otherwise the helper below searches
 *         for a mapping of the bound function's lifetimes onto the
 *         operation's lifetimes / `static` implementing the variance
 *         constraints and the bound function's declared/implied outlives
 *         bounds, so a more general bound function (for example returning
 *         `static`, or accepting independent input lifetimes) is accepted
 *         while a less general one is E300.
 *
 * Static data access rules (E003 for writes outside `unsafe`, E401 for
 * `var` globals) are per-access checks of the unsafe/conflict passes; the
 * declaration rule owned here is the top-level `const` `Sync` obligation. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"

#include "base/codes.h"
#include "intern.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/sema.h"
#include "sema/types.h"
#include "sir/tyview.h"

#include "sig.h"

/* ---- small symbol and type formatting helpers ---- */

static const char *uc_sym_text(const CheckCx *cx, Sym s) {
    const Interner *in = NULL;
    const char *p;

    if (!s)
        return "?";
    if (cx && cx->sema)
        in = cx->sema->in;
    else if (cx && cx->s)
        in = cx->s->in;
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p || !p[0])
        p = intern_str_any(s);
    return p && p[0] ? p : "?";
}

static void uc_type_text(const CheckCx *cx, const Type *t, char *buf,
                         size_t cap) {
    TyCtx *tc = NULL;

    if (!buf || cap == 0)
        return;
    buf[0] = '\0';
    if (cx) {
        tc = cx->tc;
        if (!tc && cx->gen)
            tc = cx->gen->tc;
    }
    if (tc && t)
        (void)ty_str_buf(tc, t, buf, cap);
    if (!buf[0])
        snprintf(buf, cap, "?");
}

/* ---- top-level const Sync (E304) ---- */

static int uc_check_const_sync(CheckCx *cx, const HirUnit *u) {
    uint32_t i;
    int errs = 0;

    if (!cx || !cx->diags || !u || !u->items.v)
        return 0;
    for (i = 0; i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];
        const char *reason = NULL;
        char tybuf[192];

        if (!d || d->kind != DK_CONST)
            continue;
        if (d->flags & DF_FOREIGN)
            continue;                       /* C macro / foreign constant */
        if (!d->ty)
            continue;                       /* untyped interface stub */
        if (sendsync_is_sync(cx, d->ty, &reason))
            continue;
        uc_type_text(cx, d->ty, tybuf, sizeof tybuf);
        (void)diag_add(cx->diags, SEV_ERROR, E_304, d->pos,
                       "top-level constant `%s` of type `%s` is not `Sync`: %s",
                       uc_sym_text(cx, d->name), tybuf,
                       reason && reason[0] ? reason
                                           : "the type is not `Sync`");
        errs++;
    }
    return errs;
}

/* ---- Q154 lifetime subtyping over elided signatures ---- */

typedef struct UcMap {
    uint32_t nf, no, nd;            /* fn lifetimes, op lifetimes, op domain */
    uint8_t *allowed;               /* nf * nd: 1 when value allowed */
    uint8_t *reach;                 /* nd * nd: op region outlives relation */
    uint32_t *ca, *cb;              /* bound-function lifetime constraints */
    uint32_t ncons;
    uint32_t *map;                  /* chosen op-domain value per fn lifetime */
    uint8_t *done;
    uint64_t steps;
} UcMap;

static bool uc_dom_outlives(const UcMap *m, uint32_t a, uint32_t b) {
    return m->reach[(size_t)a * m->nd + b] != 0;
}

static bool uc_allow(const UcMap *m, uint32_t v, uint32_t d) {
    return m->allowed[(size_t)v * m->nd + d] != 0;
}

static void uc_clear_allow(UcMap *m, uint32_t v, uint32_t d) {
    m->allowed[(size_t)v * m->nd + d] = 0;
}

static uint32_t uc_popcount_allowed(const UcMap *m, uint32_t v) {
    uint32_t d, n = 0;

    for (d = 0; d < m->nd; d++)
        if (uc_allow(m, v, d))
            n++;
    return n;
}

/* Apply one slot-pair constraint. For a parameter (IS_RESULT false) the
 * operation's region must outlive the bound function's instantiated region;
 * for the result (IS_RESULT true) the bound function's region must outlive
 * the operation's. Static is the longest region. */
static bool uc_slot_pair(UcMap *m, const SigSlot *f, const SigSlot *o,
                         bool is_result) {
    if (f->kind == (uint8_t)SG_TPARAM || o->kind == (uint8_t)SG_TPARAM) {
        return f->kind == (uint8_t)SG_TPARAM &&
               o->kind == (uint8_t)SG_TPARAM && f->idx == o->idx;
    }
    if (f->kind != (uint8_t)SG_STATIC && f->kind != (uint8_t)SG_LIFE)
        return false;
    if (o->kind != (uint8_t)SG_STATIC && o->kind != (uint8_t)SG_LIFE)
        return false;

    if (!is_result) {
        /* Parameter contravariance: op region outlives fn region. */
        if (f->kind == (uint8_t)SG_STATIC) {
            /* A fn expecting static accepts only a static operation region. */
            return o->kind == (uint8_t)SG_STATIC;
        }
        if (f->idx >= m->nf)
            return false;
        if (o->kind == (uint8_t)SG_STATIC)
            return true;                    /* static outlives any fn region */
        if (o->idx >= m->no)
            return false;
        {
            uint32_t d;

            for (d = 0; d < m->nd; d++)
                if (!uc_dom_outlives(m, o->idx, d))
                    uc_clear_allow(m, f->idx, d);
        }
        return uc_popcount_allowed(m, f->idx) != 0;
    }

    /* Result covariance: fn region outlives op region. */
    if (f->kind == (uint8_t)SG_STATIC)
        return true;                        /* static outlives any op region */
    if (f->idx >= m->nf)
        return false;
    if (o->kind == (uint8_t)SG_STATIC) {
        uint32_t d;

        /* Only static outlives static. */
        for (d = 0; d < m->nd; d++)
            if (d != m->no)
                uc_clear_allow(m, f->idx, d);
        return uc_allow(m, f->idx, m->no);
    }
    if (o->idx >= m->no)
        return false;
    {
        uint32_t d;

        for (d = 0; d < m->nd; d++)
            if (!uc_dom_outlives(m, d, o->idx))
                uc_clear_allow(m, f->idx, d);
    }
    return uc_popcount_allowed(m, f->idx) != 0;
}

static bool uc_slot_list(UcMap *m, const SigSlots *sf, const SigSlots *so,
                         bool is_result) {
    uint32_t i;
    SigSlots empty = { 0, NULL };

    if (!sf)
        sf = &empty;
    if (!so)
        so = &empty;
    if (sf->n != so->n)
        return false;
    if (sf->n && (!sf->s || !so->s))
        return false;
    for (i = 0; i < sf->n; i++)
        if (!uc_slot_pair(m, &sf->s[i], &so->s[i], is_result))
            return false;
    return true;
}

static bool uc_map_ok(const UcMap *m) {
    uint32_t i;

    for (i = 0; i < m->ncons; i++) {
        uint32_t a = m->ca[i], b = m->cb[i];

        if (a >= m->nf || b >= m->nf)
            return false;
        if (m->done[a] && m->done[b] &&
            !uc_dom_outlives(m, m->map[a], m->map[b]))
            return false;
    }
    return true;
}

#define UC_MAP_STEP_LIMIT 2000000u

static bool uc_map_solve(UcMap *m) {
    uint32_t v, best = UINT32_MAX, best_n = UINT32_MAX, d;

    if (m->steps++ > UC_MAP_STEP_LIMIT)
        return false;
    for (v = 0; v < m->nf; v++) {
        uint32_t n;

        if (m->done[v])
            continue;
        n = uc_popcount_allowed(m, v);
        if (n == 0)
            return false;
        if (n < best_n) {
            best_n = n;
            best = v;
            if (n == 1)
                break;
        }
    }
    if (best == UINT32_MAX)
        return true;
    for (d = 0; d < m->nd; d++) {
        if (!uc_allow(m, best, d))
            continue;
        m->map[best] = d;
        m->done[best] = 1;
        if (uc_map_ok(m) && uc_map_solve(m))
            return true;
        m->done[best] = 0;
    }
    return false;
}

/* True when FN is a lifetime subtype of OP (both already elided). */
static bool uc_sig_subtype(const SirSig *fn, const SirSig *op) {
    UcMap m;
    uint32_t i, j, cons_cap;
    bool ok = false;

    if (!fn || !op)
        return false;
    /* The receiver mode is carried by the first parameter's constructor in
     * the type shape generics already compared; a free function whose first
     * parameter is named `self` binds an operation's receiver (its `recv`
     * is 0 while the operation's is 2/3/4), so it is not compared here. */
    if (fn->diverges != op->diverges || fn->is_unsafe != op->is_unsafe ||
        fn->nparam != op->nparam)
        return false;
    if (sig_alpha_equal(fn, op))
        return true;
    if (op->nlife == UINT32_MAX)
        return false;

    memset(&m, 0, sizeof m);
    m.nf = fn->nlife;
    m.no = op->nlife;
    m.nd = op->nlife + 1u;
    if ((size_t)m.nd > SIZE_MAX / m.nd)
        return false;
    m.reach = (uint8_t *)base_calloc_n((size_t)m.nd * m.nd, 1,
                                       "sig subtype region relation");
    if (m.nf) {
        if ((size_t)m.nf > SIZE_MAX / m.nd)
            goto done;
        m.allowed = (uint8_t *)base_calloc_n((size_t)m.nf * m.nd, 1,
                                             "sig subtype allowed domains");
        for (i = 0; i < m.nf; i++)
            for (j = 0; j < m.nd; j++)
                m.allowed[(size_t)i * m.nd + j] = 1;
    }

    /* Operation guarantees: reflexivity, static outlives every region, and
     * the operation's declared and implied lifetime bounds. */
    for (i = 0; i < m.nd; i++)
        m.reach[(size_t)i * m.nd + i] = 1;
    for (j = 0; j < m.nd; j++)
        m.reach[(size_t)m.no * m.nd + j] = 1;
    if ((op->nbound && !op->bound) || (op->nimplied && !op->implied))
        goto done;
    for (i = 0; i < op->nbound; i++) {
        uint32_t lo = op->bound[i].longer, sh = op->bound[i].shorter;

        if (lo >= m.no || sh >= m.no)
            goto done;
        m.reach[(size_t)lo * m.nd + sh] = 1;
    }
    for (i = 0; i < op->nimplied; i++) {
        uint32_t lo = op->implied[i].longer, sh = op->implied[i].shorter;

        if (lo >= m.no || sh >= m.no)
            goto done;
        m.reach[(size_t)lo * m.nd + sh] = 1;
    }
    for (j = 0; j < m.nd; j++)
        for (i = 0; i < m.nd; i++) {
            uint32_t k;

            if (!m.reach[(size_t)i * m.nd + j])
                continue;
            for (k = 0; k < m.nd; k++)
                if (m.reach[(size_t)j * m.nd + k])
                    m.reach[(size_t)i * m.nd + k] = 1;
        }

    for (i = 0; i < fn->nparam; i++) {
        const SigSlots *sf = fn->pslots ? &fn->pslots[i] : NULL;
        const SigSlots *so = op->pslots ? &op->pslots[i] : NULL;

        if (!uc_slot_list(&m, sf, so, false))
            goto done;
    }
    if (!uc_slot_list(&m, &fn->rslots, &op->rslots, true))
        goto done;

    /* The bound function's declared and implied bounds must follow from the
     * operation's guarantees under the map. */
    cons_cap = fn->nbound + fn->nimplied;
    if (cons_cap) {
        m.ca = (uint32_t *)base_calloc_n(cons_cap, sizeof *m.ca,
                                         "sig subtype bounds");
        m.cb = (uint32_t *)base_calloc_n(cons_cap, sizeof *m.cb,
                                         "sig subtype bounds");
        if ((fn->nbound && !fn->bound) ||
            (fn->nimplied && !fn->implied))
            goto done;
        for (i = 0; i < fn->nbound; i++) {
            uint32_t lo = fn->bound[i].longer, sh = fn->bound[i].shorter;

            if (lo >= m.nf || sh >= m.nf)
                goto done;
            m.ca[m.ncons] = lo;
            m.cb[m.ncons] = sh;
            m.ncons++;
        }
        for (i = 0; i < fn->nimplied; i++) {
            uint32_t lo = fn->implied[i].longer, sh = fn->implied[i].shorter;

            if (lo >= m.nf || sh >= m.nf)
                goto done;
            m.ca[m.ncons] = lo;
            m.cb[m.ncons] = sh;
            m.ncons++;
        }
    }

    if (m.nf) {
        m.map = (uint32_t *)base_calloc_n(m.nf, sizeof *m.map,
                                          "sig subtype mapping");
        m.done = (uint8_t *)base_calloc_n(m.nf, 1, "sig subtype mapping");
    }
    ok = uc_map_solve(&m);

done:
    free(m.ca);
    free(m.cb);
    free(m.map);
    free(m.done);
    free(m.allowed);
    free(m.reach);
    return ok;
}

/* ---- implementation signatures over the generics stage's recorded pairs (E300) ---- */

static int uc_check_sat_sigs(CheckCx *cx, const HirUnit *u) {
    GenCtx *g;
    uint32_t n, id;
    int errs = 0;

    if (!cx || !cx->diags || !u)
        return 0;
    g = cx->gen;
    if (!g && cx->sema)
        g = gen_ctx(cx->sema);
    if (!g)
        return 0;
    n = sattab_count(g);
    for (id = 1; id <= n; id++) {
        const Sat *s = sat_get(g, id);
        const Req *req;
        const SatPair *pairs = NULL;
        uint32_t np, k;

        if (!s || s->imported || s->unit != (Unit)u)
            continue;
        req = s->req ? req_get(g, s->req) : NULL;
        if (!req)
            continue;
        np = sat_pairs(g, id, &pairs);
        if (!pairs || np == 0)
            continue;
        for (k = 0; k < np; k++) {
            const SatPair *p = &pairs[k];
            const ReqOp *rop;
            const HirDef *opdef, *fdef;
            HirDef opcopy, fcopy;
            SirSig *fsig, *osig;
            size_t before, after;

            if (p->op >= req->nops || !p->op_sig || !p->fn_sig)
                continue;
            if (p->op_sig->kind != TY_FN || p->fn_sig->kind != TY_FN)
                continue;
            rop = &req->ops[p->op];
            opdef = (const HirDef *)rop->def;
            fdef = (const HirDef *)p->fn;
            if (!opdef || !fdef)
                continue;

            /* Elide the substituted signatures the pair records. Keep the
             * declaration records for receiver mode, declared lifetimes and
             * bounds; `src_from_op` prefers the overridden `ty`. */
            opcopy = *opdef;
            opcopy.ty = p->op_sig;
            fcopy = *fdef;
            fcopy.ty = p->fn_sig;

            before = diags_count(cx->diags, SEV_ERROR);
            fsig = sig_elide(cx, &fcopy, cx->diags);
            osig = sig_elide(cx, &opcopy, cx->diags);
            after = diags_count(cx->diags, SEV_ERROR);
            if (after > before) {
                errs += (int)(after - before);
                continue;
            }
            if (!fsig || !osig)
                continue;
            if (sig_alpha_equal(fsig, osig))
                continue;
            if (uc_sig_subtype(fsig, osig))
                continue;
            (void)diag_add(cx->diags, SEV_ERROR, E_300, p->at,
                "bound function `%s` is not a lifetime subtype of operation `%s` of protocol `%s`",
                uc_sym_text(cx, fdef->name), uc_sym_text(cx, rop->name),
                uc_sym_text(cx, req->name));
            errs++;
        }
    }
    return errs;
}

int unit_checks(CheckCx *cx, const struct HirUnit *u) {
    int errs = 0;

    errs += uc_check_const_sync(cx, u);
    errs += uc_check_sat_sigs(cx, u);
    return errs;
}
