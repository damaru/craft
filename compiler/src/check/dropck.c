/* M5c c12: Drop-Check Rule slot mask (spec/borrow-checker.md §10.4,
 * Q192/Q207, SI-067; plan Interface `TyView.drop_slots`).
 *
 * `drop_slots` returns, for a type T, a bit mask parallel to the canonical
 * slot sequence of T (`ty_slots`, c11): bit i is 1 when dropping a value of
 * type T uses the lifetime of slot i.  A drop that uses a lifetime keeps
 * every loan in that lifetime live at the drop point.
 *
 * The rule of §10.4 is implemented as a declaration profile (one lifetime
 * bit and one type-parameter mode per declared parameter) computed by a
 * monotone fixed point over fields/variant payloads and the declaration's
 * `Drop` satisfaction:
 *
 *   - a field (or payload) type contributes the parameters it uses on drop;
 *     reference-like leaf types (`ref`, `mut`, slices, `str`, `dyn_ref`,
 *     `dyn_mut`, `ptr`, function values) use no lifetime on drop, so they
 *     contribute nothing;
 *   - `own(T)` and `gc(T)` treat `T` as `may_dangle(T)`: they recurse into
 *     T's own drop usage;
 *   - an ADT's profile applies each of its parameter modes to the concrete
 *     argument: NONE ignores it, REC applies `drop_slots` to the argument
 *     (the argument itself uses lifetimes on drop), FULL marks every slot in
 *     the argument live;
 *   - a declaration with a `Drop` satisfaction always uses every lifetime
 *     argument of C, and for each type argument Ti of C uses all slots of
 *     Ti unless the corresponding satisfaction parameter is `may_dangle`;
 *     a may_dangle argument uses only the slots Ti itself uses on drop.
 *     The `may_dangle` bitmask is the one M4 records on the `Sat` (SI-067:
 *     bit i is parameter i of the satisfaction's generics list); when no
 *     satisfaction table is available the rule is conservative (all slots
 *     live for a drop-bearing declaration);
 *   - `Held(a, T)` has no data and no drop, so its slots are not live.
 *
 * `Vec(ref(a, T))` is the canonical accepted case: Vec's `Drop` satisfaction
 * has `may_dangle(T)`, `ref(a, T)` is a leaf borrow using no lifetime on
 * drop, so slot `a` is not drop-live.  A non-may_dangle destructor such as
 * `Audit(T)` uses all slots of Ti, so `Audit(ref(a, T))` keeps `a` live.
 *
 * Exposed prototype (no shared header declares it yet):
 *   uint32_t drop_slots(TyCtx *tc, GenCtx *g, const struct Env *env,
 *                       const Type *t, uint8_t *mask, uint32_t cap);
 * The callback returns the total slot count (same as ty_slots(t)); up to
 * `cap` bytes of `mask` are written.  `g` and `env` may be NULL for
 * non-Drop types; a Drop satisfaction with no table is treated
 * conservatively. */

#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "sema/types.h"
#include "sema/generics.h"
#include "sema/reqs.h"
#include "sir/tyview.h"

enum { DK_MODE_NONE = 0, DK_MODE_REC = 1, DK_MODE_FULL = 2 };

typedef struct DkNode {
    const void *decl;
    uint32_t nlife, ntype, nct;
    uint8_t *life;                      /* 1 = lifetime parameter used on drop */
    uint8_t *mode;                      /* DK_MODE_* per type parameter */
    bool scan;
} DkNode;

typedef struct DkTab {
    DkNode *v;
    uint32_t n, cap;
} DkTab;

static const Type *dk_norm(const Type *t) {
    t = ty_prune(t);
    while (t && t->kind == TY_CONST && t->elem)
        t = ty_prune(t->elem);
    return t;
}

static bool dk_is_held(const TyHost *h, const void *decl) {
    uint32_t f;

    if (!h || !h->flags || !decl)
        return false;
    f = h->flags(h->self, decl, NULL);
    return (f & ADF_HELD) != 0;
}

static bool dk_has_drop_flag(const TyHost *h, const void *decl) {
    uint32_t f;

    if (!h || !h->flags || !decl)
        return false;
    f = h->flags(h->self, decl, NULL);
    return (f & ADF_HAS_DROP) != 0;
}

static uint8_t dk_mode_join(uint8_t a, uint8_t b) {
    if (a == DK_MODE_FULL || b == DK_MODE_FULL)
        return DK_MODE_FULL;
    if (a == DK_MODE_REC || b == DK_MODE_REC)
        return DK_MODE_REC;
    return DK_MODE_NONE;
}

static DkNode *dk_tab_find(DkTab *t, const void *decl) {
    uint32_t i;

    for (i = 0; i < t->n; i++)
        if (t->v[i].decl == decl)
            return &t->v[i];
    return NULL;
}

static DkNode *dk_tab_add(DkTab *t, const void *decl, uint32_t nlife, uint32_t ntype,
                          uint32_t nct) {
    DkNode *nd = dk_tab_find(t, decl);

    if (nd)
        return nd;
    if (t->n == t->cap) {
        uint32_t cap = t->cap ? t->cap * 2u : 8u;
        DkNode *nv = (DkNode *)xrealloc(t->v, (size_t)cap * sizeof *nv);

        t->v = nv;
        t->cap = cap;
    }
    nd = &t->v[t->n++];
    memset(nd, 0, sizeof *nd);
    nd->decl = decl;
    nd->nlife = nlife;
    nd->ntype = ntype;
    nd->nct = nct;
    if (nlife)
        nd->life = (uint8_t *)xcalloc(nlife, 1);
    if (ntype)
        nd->mode = (uint8_t *)xcalloc(ntype, 1);
    return nd;
}

static void dk_tab_free(DkTab *t) {
    uint32_t i;

    for (i = 0; i < t->n; i++) {
        free(t->v[i].life);
        free(t->v[i].mode);
    }
    free(t->v);
    t->v = NULL;
    t->n = t->cap = 0;
}

static const Type *dk_raw_field(const TyHost *h, TyCtx *tc, const void *decl, uint32_t i) {
    const Type *adt = ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0);

    if (!h || !h->field)
        return NULL;
    return h->field(h->self, adt, i);
}

static const Type *dk_raw_vfield(const TyHost *h, TyCtx *tc, const void *decl,
                                 uint32_t v, uint32_t i) {
    const Type *adt = ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0);

    if (!h || !h->variant_field)
        return NULL;
    return h->variant_field(h->self, adt, v, i);
}

/* ---- graph collection ---- */

static void dk_collect_type(DkTab *t, TyCtx *tc, const TyHost *h, const Type *ty);

static void dk_collect_adt(DkTab *t, TyCtx *tc, const TyHost *h, const Type *adt) {
    DkNode *nd;
    uint32_t n, v, nv, i;

    if (!adt || adt->kind != TY_ADT || !adt->decl)
        return;
    if (dk_is_held(h, adt->decl))
        return;
    nd = dk_tab_add(t, adt->decl, adt->nrg, adt->n, adt->nct);
    if (!h || !nd || nd->scan)
        return;
    nd->scan = true;
    n = h->nfields ? h->nfields(h->self, adt) : 0;
    for (i = 0; i < n; i++)
        dk_collect_type(t, tc, h, dk_raw_field(h, tc, adt->decl, i));
    nv = h->nvariants ? h->nvariants(h->self, adt->decl) : 0;
    for (v = 0; v < nv; v++) {
        n = h->variant_nfields ? h->variant_nfields(h->self, adt, v) : 0;
        for (i = 0; i < n; i++)
            dk_collect_type(t, tc, h, dk_raw_vfield(h, tc, adt->decl, v, i));
    }
}

static void dk_collect_type(DkTab *t, TyCtx *tc, const TyHost *h, const Type *ty) {
    const Type *u = dk_norm(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_STR: case TY_PRIM: case TY_PARAM: case TY_ERR: case TY_VAR:
    case TY_VEC: case TY_MASK: case TY_COUNT:
        return;
    case TY_OWN: case TY_GC: case TY_REF: case TY_MUT: case TY_SLICE:
    case TY_SLICE_MUT: case TY_PTR: case TY_ARRAY: case TY_CONST:
        dk_collect_type(t, tc, h, u->elem);
        return;
    case TY_TUPLE: case TY_FN:
        for (i = 0; i < u->n; i++)
            dk_collect_type(t, tc, h, u->kids ? u->kids[i] : NULL);
        if (u->kind == TY_FN)
            dk_collect_type(t, tc, h, u->elem);
        return;
    case TY_DYN:
        for (i = 0; i < u->n; i++)
            dk_collect_type(t, tc, h, u->kids ? u->kids[i] : NULL);
        return;
    case TY_ADT:
        dk_collect_adt(t, tc, h, u);
        return;
    default:
        return;
    }
}

/* ---- abstract drop-usage over a declaration's parameters ---- */

static void dk_mark_region(const Region *r, uint32_t nlife, uint8_t *out_life) {
    if (!r || !out_life || r->k != RG_NAMED)
        return;
    if (r->idx < nlife)
        out_life[r->idx] = 1;
}

static void dk_mark_full(TyCtx *tc, const Type *ty, uint32_t nlife, uint32_t ntype,
                         uint8_t *out_life, uint8_t *out_mode) {
    const Type *u = dk_norm(ty);
    uint32_t i;

    (void)tc;
    if (!u)
        return;
    switch (u->kind) {
    case TY_PARAM:
        if (out_mode && u->idx < ntype)
            out_mode[u->idx] = DK_MODE_FULL;
        return;
    case TY_STR:
        dk_mark_region(u->rg, nlife, out_life);
        return;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
        dk_mark_region(u->rg, nlife, out_life);
        dk_mark_full(tc, u->elem, nlife, ntype, out_life, out_mode);
        return;
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        dk_mark_full(tc, u->elem, nlife, ntype, out_life, out_mode);
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            dk_mark_full(tc, u->kids ? u->kids[i] : NULL, nlife, ntype,
                         out_life, out_mode);
        return;
    case TY_FN:
        for (i = 0; i < u->n; i++)
            dk_mark_full(tc, u->kids ? u->kids[i] : NULL, nlife, ntype,
                         out_life, out_mode);
        dk_mark_full(tc, u->elem, nlife, ntype, out_life, out_mode);
        return;
    case TY_ADT:
        for (i = 0; i < u->nrg; i++)
            dk_mark_region(u->rgs ? u->rgs[i] : NULL, nlife, out_life);
        for (i = 0; i < u->n; i++)
            dk_mark_full(tc, u->kids ? u->kids[i] : NULL, nlife, ntype,
                         out_life, out_mode);
        return;
    case TY_DYN:
        dk_mark_region(u->rg, nlife, out_life);
        for (i = 0; i < u->n; i++)
            dk_mark_full(tc, u->kids ? u->kids[i] : NULL, nlife, ntype,
                         out_life, out_mode);
        return;
    default:
        return;
    }
}

static void dk_abstract_drop(TyCtx *tc, const TyHost *h, DkTab *tab,
                             const Type *ty, uint32_t nlife, uint32_t ntype,
                             uint8_t *out_life, uint8_t *out_mode);

static void dk_merge_out(uint32_t nlife, uint32_t ntype,
                         const uint8_t *src_life, const uint8_t *src_mode,
                         uint8_t *out_life, uint8_t *out_mode) {
    uint32_t i;

    if (out_life)
        for (i = 0; i < nlife; i++)
            if (src_life && src_life[i])
                out_life[i] = 1;
    if (out_mode)
        for (i = 0; i < ntype; i++)
            if (src_mode)
                out_mode[i] = dk_mode_join(out_mode[i], src_mode[i]);
}

static void dk_apply_adt(TyCtx *tc, const TyHost *h, DkTab *tab, const Type *u,
                         uint32_t nlife, uint32_t ntype,
                         uint8_t *out_life, uint8_t *out_mode) {
    DkNode *en;
    uint32_t k;

    if (dk_is_held(h, u->decl))
        return;                         /* marker: no data, no drop */
    en = dk_tab_find(tab, u->decl);
    if (!en) {
        dk_mark_full(tc, u, nlife, ntype, out_life, out_mode);
        return;
    }
    for (k = 0; k < u->nrg; k++) {
        bool used = k < en->nlife ? en->life[k] != 0 : true;

        if (used)
            dk_mark_region(u->rgs ? u->rgs[k] : NULL, nlife, out_life);
    }
    for (k = 0; k < u->n; k++) {
        uint8_t mode = k < en->ntype ? en->mode[k] : DK_MODE_FULL;
        const Type *kid = u->kids ? u->kids[k] : NULL;

        if (mode == DK_MODE_NONE)
            continue;
        if (mode == DK_MODE_FULL) {
            dk_mark_full(tc, kid, nlife, ntype, out_life, out_mode);
        } else {
            uint8_t *tl = nlife ? (uint8_t *)xcalloc(nlife, 1) : NULL;
            uint8_t *tm = ntype ? (uint8_t *)xcalloc(ntype, 1) : NULL;

            dk_abstract_drop(tc, h, tab, kid, nlife, ntype, tl, tm);
            dk_merge_out(nlife, ntype, tl, tm, out_life, out_mode);
            free(tl);
            free(tm);
        }
    }
}

static void dk_abstract_drop(TyCtx *tc, const TyHost *h, DkTab *tab,
                             const Type *ty, uint32_t nlife, uint32_t ntype,
                             uint8_t *out_life, uint8_t *out_mode) {
    const Type *u = dk_norm(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_PARAM:
        if (out_mode && u->idx < ntype)
            out_mode[u->idx] = dk_mode_join(out_mode[u->idx], DK_MODE_REC);
        return;
    case TY_OWN: case TY_GC:
        /* own(T) treats T as may_dangle(T): recurse into T's drop usage. */
        dk_abstract_drop(tc, h, tab, u->elem, nlife, ntype, out_life, out_mode);
        return;
    case TY_ARRAY:
        dk_abstract_drop(tc, h, tab, u->elem, nlife, ntype, out_life, out_mode);
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            dk_abstract_drop(tc, h, tab, u->kids ? u->kids[i] : NULL,
                             nlife, ntype, out_life, out_mode);
        return;
    case TY_ADT:
        dk_apply_adt(tc, h, tab, u, nlife, ntype, out_life, out_mode);
        return;
    case TY_DYN:
        if ((DynKind)(u->aux & 3) == DYN_OWN)
            dk_mark_full(tc, u, nlife, ntype, out_life, out_mode);
        return;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
    case TY_STR: case TY_PTR: case TY_FN:
        /* Leaf borrows and function values use no lifetime on drop. */
        return;
    case TY_VEC: case TY_MASK: case TY_PRIM: case TY_ERR: case TY_VAR:
    case TY_COUNT:
    default:
        return;
    }
}

/* ---- Drop satisfaction rule (rule 2) ---- */

static ReqId dk_drop_req(GenCtx *g) {
    ReqId r;
    Decl d;

    if (!g || !g->host.wk)
        return 0;
    r = req_known(g, PR_DROP);
    if (r)
        return r;
    d = g->host.wk(g->host.ud, (uint32_t)PR_DROP);
    return d ? req_by_decl(g, d) : 0;
}

static void dk_rule2(TyCtx *tc, GenCtx *g, const struct Env *env,
                     const TyHost *h, DkNode *nd) {
    const Type **targs = NULL;
    const ConstTerm **cargs = NULL;
    const Type *self;
    Resolution res;
    ReqId rid;
    uint32_t i;
    bool has_drop;

    if (!nd)
        return;
    if (dk_is_held(h, nd->decl)) {
        for (i = 0; i < nd->nlife; i++)
            nd->life[i] = 0;
        for (i = 0; i < nd->ntype; i++)
            nd->mode[i] = DK_MODE_NONE;
        return;
    }
    has_drop = dk_has_drop_flag(h, nd->decl);
    rid = dk_drop_req(g);
    if (!rid) {
        if (has_drop) {
            for (i = 0; i < nd->nlife; i++)
                nd->life[i] = 1;
            for (i = 0; i < nd->ntype; i++)
                nd->mode[i] = DK_MODE_FULL;
        }
        return;
    }
    if (nd->ntype) {
        targs = (const Type **)xcalloc(nd->ntype, sizeof *targs);
        for (i = 0; i < nd->ntype; i++)
            targs[i] = ty_param(tc, nd->decl, i);
    }
    {
        const Region **rr = nd->nlife
            ? (const Region **)xcalloc(nd->nlife, sizeof *rr) : NULL;

        for (i = 0; i < nd->nlife; i++)
            rr[i] = region_named(tc, 0, i);
        if (nd->nct) {
            cargs = (const ConstTerm **)xcalloc(nd->nct, sizeof *cargs);
            for (i = 0; i < nd->nct; i++)
                cargs[i] = cterm_param(tc, nd->decl, i);
        }
        self = ty_adt(tc, nd->decl, targs, nd->ntype, rr, nd->nlife,
                      cargs, nd->nct);
        free(rr);
    }
    free(targs);
    free(cargs);
    res = req_resolve(g, env, rid, &self, 1, RM_STRICT);
    if (res.kind == RES_FOUND && res.sat) {
        const Sat *s = res.sat;
        const Type *pat = s->args && s->nargs ? dk_norm(s->args[0]) : NULL;

        /* Every lifetime argument of C is always used. */
        for (i = 0; i < nd->nlife; i++)
            nd->life[i] = 1;
        if (pat && pat->kind == TY_ADT && pat->decl == nd->decl &&
            pat->n == nd->ntype) {
            for (i = 0; i < nd->ntype; i++) {
                const Type *pj = pat->kids ? pat->kids[i] : NULL;
                bool md = pj && pj->kind == TY_PARAM && pj->decl == s->def &&
                          pj->idx < 32 &&
                          (s->may_dangle & (1u << pj->idx)) != 0;

                if (md)
                    nd->mode[i] = dk_mode_join(nd->mode[i], DK_MODE_REC);
                else
                    nd->mode[i] = DK_MODE_FULL;
            }
        } else {
            for (i = 0; i < nd->ntype; i++)
                nd->mode[i] = DK_MODE_FULL;
        }
    } else if (has_drop) {
        /* A destructor exists but its satisfaction is not in the table:
         * conservative reading of the Drop-Check Rule. */
        for (i = 0; i < nd->nlife; i++)
            nd->life[i] = 1;
        for (i = 0; i < nd->ntype; i++)
            nd->mode[i] = DK_MODE_FULL;
    }
}

static void dk_profile_get(TyCtx *tc, GenCtx *g, const struct Env *env,
                           const void *decl, uint32_t nlife, uint32_t ntype,
                           uint32_t nct, uint8_t *out_life, uint8_t *out_mode) {
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    DkTab tab;
    DkNode *root, *nd;
    uint8_t *nl = NULL, *nm = NULL;
    uint32_t maxl = 0, maxn = 0, iter, i, j;

    if (!tc || !decl)
        return;
    memset(&tab, 0, sizeof tab);
    root = dk_tab_add(&tab, decl, nlife, ntype, nct);
    dk_collect_adt(&tab, tc, h, ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0));
    if (!h) {
        for (i = 0; i < tab.n; i++) {
            for (j = 0; j < tab.v[i].nlife; j++)
                tab.v[i].life[j] = 1;
            for (j = 0; j < tab.v[i].ntype; j++)
                tab.v[i].mode[j] = DK_MODE_FULL;
        }
    } else {
        for (i = 0; i < tab.n; i++) {
            dk_rule2(tc, g, env, h, &tab.v[i]);
            if (tab.v[i].nlife > maxl)
                maxl = tab.v[i].nlife;
            if (tab.v[i].ntype > maxn)
                maxn = tab.v[i].ntype;
        }
        if (maxl)
            nl = (uint8_t *)xcalloc(maxl, 1);
        if (maxn)
            nm = (uint8_t *)xcalloc(maxn, 1);
        for (iter = 0; iter < 64; iter++) {
            bool changed = false;

            /* dk_apply_adt may not grow tab: abstract_drop falls back to
             * conservative full when a node is missing, so pointers are
             * stable in this loop. */
            for (i = 0; i < tab.n; i++) {
                uint32_t n, v, nv;
                const Type *raw;

                nd = &tab.v[i];
                for (j = 0; j < nd->nlife; j++)
                    nl[j] = 0;
                for (j = 0; j < nd->ntype; j++)
                    nm[j] = DK_MODE_NONE;
                raw = ty_adt(tc, nd->decl, NULL, 0, NULL, 0, NULL, 0);
                n = h->nfields ? h->nfields(h->self, raw) : 0;
                for (j = 0; j < n; j++)
                    dk_abstract_drop(tc, h, &tab, dk_raw_field(h, tc, nd->decl, j),
                                     nd->nlife, nd->ntype, nl, nm);
                nv = h->nvariants ? h->nvariants(h->self, nd->decl) : 0;
                for (v = 0; v < nv; v++) {
                    n = h->variant_nfields ? h->variant_nfields(h->self, raw, v) : 0;
                    for (j = 0; j < n; j++)
                        dk_abstract_drop(tc, h, &tab,
                                         dk_raw_vfield(h, tc, nd->decl, v, j),
                                         nd->nlife, nd->ntype, nl, nm);
                }
                for (j = 0; j < nd->nlife; j++)
                    if (nl[j] && !nd->life[j]) {
                        nd->life[j] = 1;
                        changed = true;
                    }
                for (j = 0; j < nd->ntype; j++) {
                    uint8_t m = dk_mode_join(nd->mode[j], nm[j]);

                    if (m != nd->mode[j]) {
                        nd->mode[j] = m;
                        changed = true;
                    }
                }
            }
            if (!changed)
                break;
        }
        free(nl);
        free(nm);
    }
    root = dk_tab_find(&tab, decl);
    if (root) {
        for (i = 0; i < nlife; i++)
            if (out_life)
                out_life[i] = i < root->nlife ? root->life[i] : 1;
        for (i = 0; i < ntype; i++)
            if (out_mode)
                out_mode[i] = i < root->ntype ? root->mode[i] : DK_MODE_FULL;
    }
    dk_tab_free(&tab);
}

/* ---- concrete slot mask walk ---- */

typedef struct DkW {
    TyCtx *tc;
    GenCtx *g;
    const struct Env *env;
    const TyHost *h;
    uint8_t *mask;
    uint32_t cap;
    uint32_t n;
} DkW;

static void dk_slot(DkW *w, int live) {
    if (w->mask && w->n < w->cap)
        w->mask[w->n] = live ? 1 : 0;
    w->n++;
}

/* Emit LIVE (0 or 1) for every slot in T's canonical sequence. */
static void dk_emit_tree(DkW *w, const Type *ty, int live) {
    const Type *u = dk_norm(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_STR:
        dk_slot(w, live);
        return;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
        dk_slot(w, live);
        dk_emit_tree(w, u->elem, live);
        return;
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        dk_emit_tree(w, u->elem, live);
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            dk_emit_tree(w, u->kids ? u->kids[i] : NULL, live);
        return;
    case TY_FN:
        for (i = 0; i < u->n; i++)
            dk_emit_tree(w, u->kids ? u->kids[i] : NULL, live);
        dk_emit_tree(w, u->elem, live);
        return;
    case TY_ADT:
        for (i = 0; i < u->nrg; i++)
            dk_slot(w, live);
        for (i = 0; i < u->n; i++)
            dk_emit_tree(w, u->kids ? u->kids[i] : NULL, live);
        return;
    case TY_DYN:
        dk_slot(w, live);
        for (i = 0; i < u->n; i++)
            dk_emit_tree(w, u->kids ? u->kids[i] : NULL, live);
        return;
    default:
        return;
    }
}

static void dk_walk(DkW *w, const Type *ty) {
    const Type *u = dk_norm(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
    case TY_STR: case TY_PTR: case TY_FN:
        dk_emit_tree(w, u, 0);
        return;
    case TY_OWN: case TY_GC: case TY_ARRAY:
        dk_walk(w, u->elem);
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            dk_walk(w, u->kids ? u->kids[i] : NULL);
        return;
    case TY_DYN:
        if ((DynKind)(u->aux & 3) == DYN_OWN)
            dk_emit_tree(w, u, 1);
        else
            dk_emit_tree(w, u, 0);
        return;
    case TY_ADT: {
        uint8_t *life, *mode;

        if (dk_is_held(w->h, u->decl)) {
            dk_emit_tree(w, u, 0);
            return;
        }
        life = u->nrg ? (uint8_t *)xcalloc(u->nrg, 1) : NULL;
        mode = u->n ? (uint8_t *)xcalloc(u->n, 1) : NULL;
        dk_profile_get(w->tc, w->g, w->env, u->decl, u->nrg, u->n, u->nct,
                       life, mode);
        for (i = 0; i < u->nrg; i++)
            dk_slot(w, life && life[i] ? 1 : 0);
        for (i = 0; i < u->n; i++) {
            uint8_t m = mode ? mode[i] : DK_MODE_FULL;
            const Type *kid = u->kids ? u->kids[i] : NULL;

            if (m == DK_MODE_FULL)
                dk_emit_tree(w, kid, 1);
            else if (m == DK_MODE_REC)
                dk_walk(w, kid);
            else
                dk_emit_tree(w, kid, 0);
        }
        free(life);
        free(mode);
        return;
    }
    case TY_PARAM: case TY_PRIM: case TY_ERR: case TY_VAR:
    case TY_VEC: case TY_MASK: case TY_COUNT:
    default:
        return;
    }
}

uint32_t drop_slots(TyCtx *tc, GenCtx *g, const struct Env *env, const Type *t,
                    uint8_t *mask, uint32_t cap) {
    DkW w;

    memset(&w, 0, sizeof w);
    w.tc = tc;
    w.g = g;
    w.env = env;
    w.h = tc ? tyctx_host(tc) : NULL;
    w.mask = mask;
    w.cap = cap;
    dk_walk(&w, t);
    return w.n;
}
