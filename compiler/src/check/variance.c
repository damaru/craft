/* M5c c10: declaration variance and slot variance composition
 * (spec/borrow-checker.md §10.6, spec/generics.md §2).
 *
 * A generic struct, enum or union has one variance per declared lifetime
 * parameter and per declared type parameter, computed from its field (and
 * variant payload) types by a monotone fixed point.  The lattice is
 *
 *     SV_BIV  <  SV_CO, SV_CONTRA  <  SV_INV
 *
 * with join(CO, CONTRA) = INV.  A parameter that never occurs is BIV; a
 * parameter occurring in both co- and contravariant positions is INV.
 * Recursive declarations converge because every step only moves a parameter
 * up this lattice.
 *
 * Variance composition is the usual multiplication:
 *   CO ∘ x      = x
 *   CONTRA ∘ CO = CONTRA,  CONTRA ∘ CONTRA = CO,  CONTRA ∘ INV = INV
 *   INV ∘ x     = INV
 *   BIV ∘ x     = BIV
 *
 * Built-in constructors follow §10.6: ref/slice/str/dyn_ref and their
 * closures are covariant in the lifetime and the pointee; mut/slice_mut/
 * dyn_mut are covariant in the lifetime and invariant in the pointee;
 * Held(a, T) is treated as mut(a, T); own/gc/array/tuple are covariant;
 * ptr is invariant; function types are contravariant in parameters and
 * covariant in the result; dyn_own(R + a) is covariant in its lifetime bound
 * and invariant in erased payload arguments.  Interior-mutability type heads
 * (Mutex, Atomic, Cell, RefCell, ... and GC-carrying container heads) are
 * invariant in their type parameters regardless of their declared fields.
 *
 * Exposed prototypes (the shared check headers predate c10 and declare none):
 *
 *   SirVariance variance_compose(SirVariance outer, SirVariance inner);
 *   SirVariance variance_join(SirVariance a, SirVariance b);
 *   void variance_of_decl(TyCtx *tc, const void *decl,
 *                         uint32_t nlife, uint32_t ntype,
 *                         SirVariance *life, SirVariance *type);
 *   void variance_of_adt(TyCtx *tc, const Type *adt,
 *                        SirVariance *life, uint32_t nlife,
 *                        SirVariance *type, uint32_t ntype);
 *
 * `variance_of_decl` writes the declaration's variance arrays (life has
 * `nlife` entries, type has `ntype`).  `variance_of_adt` takes the counts
 * from the ADT application (`adt->nrg`, `adt->n`) and writes up to the given
 * capacities.  Both are used by c11's `ty_slots`; c30 wires them into the
 * TyView. */

#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "sema/types.h"
#include "sir/tyview.h"

typedef struct VarNode {
    const void *decl;
    uint32_t nlife, ntype;
    SirVariance *life;
    SirVariance *type;
    bool interior;
    bool scan;                          /* graph collection visited */
} VarNode;

typedef struct VarTab {
    VarNode *v;
    uint32_t n, cap;
} VarTab;

static const Type *norm_type(const Type *t) {
    t = ty_prune(t);
    while (t && t->kind == TY_CONST && t->elem)
        t = ty_prune(t->elem);
    return t;
}

SirVariance variance_join(SirVariance a, SirVariance b) {
    if (a == SV_BIV)
        return b;
    if (b == SV_BIV)
        return a;
    if (a == b)
        return a;
    return SV_INV;
}

SirVariance variance_compose(SirVariance outer, SirVariance inner) {
    if (outer == SV_BIV || inner == SV_BIV)
        return SV_BIV;
    if (outer == SV_INV || inner == SV_INV)
        return SV_INV;
    if (outer == SV_CO)
        return inner;
    /* outer == SV_CONTRA */
    return inner == SV_CO ? SV_CONTRA : SV_CO;
}

static const char *decl_name(const TyHost *h, const void *decl) {
    Sym s;

    if (!h || !h->name)
        return NULL;
    s = h->name(h->self, decl);
    return s ? intern_str_any(s) : NULL;
}

/* The closed interior-mutability list of language §7.2 / borrow-checker §10.6
 * (and the GC-carrying container heads). */
static bool name_is_interior(const char *s) {
    static const char *const names[] = {
        "Atomic", "Mutex", "RwLock", "Condvar", "Cell", "RefCell", "Dyn",
        "Task", "Channel", "Arena", "Rc", "Arc", "Weak", "ArcWeak",
        "Logger", "Signals"
    };
    size_t i;

    if (!s)
        return false;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(s, names[i]) == 0)
            return true;
    return false;
}

static bool decl_is_interior(const TyHost *h, const void *decl) {
    uint32_t f = 0;

    if (!h)
        return false;
    if (h->flags)
        f = h->flags(h->self, decl, NULL);
    if (f & ADF_HELD)
        return false;
    if (f & ADF_GC_CARRYING)
        return true;
    if (name_is_interior(decl_name(h, decl)))
        return true;
    return false;
}

static bool decl_is_held(const TyHost *h, const void *decl) {
    uint32_t f;

    if (!h || !h->flags)
        return false;
    f = h->flags(h->self, decl, NULL);
    return (f & ADF_HELD) != 0;
}

static VarNode *tab_find(VarTab *t, const void *decl) {
    uint32_t i;

    for (i = 0; i < t->n; i++)
        if (t->v[i].decl == decl)
            return &t->v[i];
    return NULL;
}

static VarNode *tab_add(VarTab *t, const void *decl, uint32_t nlife, uint32_t ntype,
                        const TyHost *h) {
    VarNode *nd = tab_find(t, decl);

    if (nd)
        return nd;
    if (t->n == t->cap) {
        uint32_t cap = t->cap ? t->cap * 2u : 8u;
        VarNode *nv = (VarNode *)xrealloc(t->v, (size_t)cap * sizeof *nv);

        t->v = nv;
        t->cap = cap;
    }
    nd = &t->v[t->n++];
    memset(nd, 0, sizeof *nd);
    nd->decl = decl;
    nd->nlife = nlife;
    nd->ntype = ntype;
    if (nlife) {
        uint32_t j;

        nd->life = (SirVariance *)xcalloc(nlife, sizeof *nd->life);
        for (j = 0; j < nlife; j++)
            nd->life[j] = SV_BIV;
    }
    if (ntype) {
        uint32_t j;

        nd->type = (SirVariance *)xcalloc(ntype, sizeof *nd->type);
        for (j = 0; j < ntype; j++)
            nd->type[j] = SV_BIV;
    }
    nd->interior = decl_is_interior(h, decl);
    return nd;
}

/* A raw field/payload type of DECL: the zero-arg application leaves the
 * declaration's TY_PARAM and RG_NAMED parameter references unsubstituted. */
static const Type *raw_field(const TyHost *h, TyCtx *tc, const void *decl, uint32_t i) {
    const Type *adt = ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0);

    if (!h || !h->field)
        return NULL;
    return h->field(h->self, adt, i);
}

static const Type *raw_vfield(const TyHost *h, TyCtx *tc, const void *decl,
                              uint32_t v, uint32_t i) {
    const Type *adt = ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0);

    if (!h || !h->variant_field)
        return NULL;
    return h->variant_field(h->self, adt, v, i);
}

/* ---- graph collection ---- */

static void collect_type(VarTab *t, TyCtx *tc, const TyHost *h, const Type *ty);

static void collect_adt(VarTab *t, TyCtx *tc, const TyHost *h, const Type *adt) {
    VarNode *nd;
    uint32_t n, v, nv, i;

    if (!adt || adt->kind != TY_ADT || !adt->decl)
        return;
    if (decl_is_held(h, adt->decl))
        return;
    nd = tab_add(t, adt->decl, adt->nrg, adt->n, h);
    if (!h || !nd || nd->scan)
        return;
    nd->scan = true;
    n = h->nfields ? h->nfields(h->self, adt) : 0;
    for (i = 0; i < n; i++)
        collect_type(t, tc, h, raw_field(h, tc, adt->decl, i));
    nv = h->nvariants ? h->nvariants(h->self, adt->decl) : 0;
    for (v = 0; v < nv; v++) {
        n = h->variant_nfields ? h->variant_nfields(h->self, adt, v) : 0;
        for (i = 0; i < n; i++)
            collect_type(t, tc, h, raw_vfield(h, tc, adt->decl, v, i));
    }
}

static void collect_type(VarTab *t, TyCtx *tc, const TyHost *h, const Type *ty) {
    const Type *u = norm_type(ty);
    uint32_t i;

    if (!u)
        return;
    switch (u->kind) {
    case TY_STR: case TY_PRIM: case TY_PARAM: case TY_ERR: case TY_VAR:
    case TY_VEC: case TY_MASK: case TY_COUNT:
        return;
    case TY_OWN: case TY_GC: case TY_REF: case TY_MUT: case TY_SLICE:
    case TY_SLICE_MUT: case TY_PTR: case TY_ARRAY: case TY_CONST:
        collect_type(t, tc, h, u->elem);
        return;
    case TY_TUPLE: case TY_FN:
        for (i = 0; i < u->n; i++)
            collect_type(t, tc, h, u->kids ? u->kids[i] : NULL);
        if (u->kind == TY_FN)
            collect_type(t, tc, h, u->elem);
        return;
    case TY_DYN:
        for (i = 0; i < u->n; i++)
            collect_type(t, tc, h, u->kids ? u->kids[i] : NULL);
        return;
    case TY_ADT:
        collect_adt(t, tc, h, u);
        return;
    default:
        return;
    }
}

/* ---- occurrence walk for one declaration's params ---- */

static void add_life(VarNode *owner, SirVariance acc_life[], const Region *r,
                     SirVariance outer) {
    uint32_t idx;

    if (!r || !owner || outer == SV_BIV)
        return;
    if (r->k != RG_NAMED)
        return;
    idx = r->idx;
    if (idx >= owner->nlife)
        return;
    acc_life[idx] = variance_join(acc_life[idx], outer);
}

static void add_type(VarNode *owner, SirVariance acc_type[], const Type *t,
                     SirVariance outer) {
    uint32_t idx;

    if (!t || !owner || outer == SV_BIV)
        return;
    if (t->kind != TY_PARAM)
        return;
    idx = t->idx;
    if (idx >= owner->ntype)
        return;
    acc_type[idx] = variance_join(acc_type[idx], outer);
}

static void walk_occ(VarTab *tab, VarNode *owner, const Type *ty,
                     SirVariance outer, SirVariance acc_life[],
                     SirVariance acc_type[], const TyHost *h);

static void walk_adt_occ(VarTab *tab, VarNode *owner, const Type *u,
                         SirVariance outer, SirVariance acc_life[],
                         SirVariance acc_type[], const TyHost *h) {
    VarNode *en;
    uint32_t i;

    if (outer == SV_BIV)
        return;
    if (decl_is_held(h, u->decl)) {
        /* Held(a, T) is mut(a, T): covariant in a, invariant in T. */
        for (i = 0; i < u->nrg; i++)
            add_life(owner, acc_life, u->rgs ? u->rgs[i] : NULL, outer);
        for (i = 0; i < u->n; i++)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL,
                     variance_compose(outer, SV_INV), acc_life, acc_type, h);
        return;
    }
    en = tab_find(tab, u->decl);
    if (!en) {
        /* The collection walk covers every reachable ADT; if a type is
         * somehow unseen, treat its parameters conservatively. */
        for (i = 0; i < u->nrg; i++)
            add_life(owner, acc_life, u->rgs ? u->rgs[i] : NULL, outer);
        for (i = 0; i < u->n; i++)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL,
                     variance_compose(outer, SV_INV), acc_life, acc_type, h);
        return;
    }
    for (i = 0; i < u->nrg; i++) {
        SirVariance pv = i < en->nlife ? en->life[i] : SV_INV;
        SirVariance v = variance_compose(outer, pv);

        add_life(owner, acc_life, u->rgs ? u->rgs[i] : NULL, v);
    }
    for (i = 0; i < u->n; i++) {
        SirVariance pv = i < en->ntype ? en->type[i] : SV_INV;
        SirVariance v = variance_compose(outer, pv);

        if (v != SV_BIV)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL, v,
                     acc_life, acc_type, h);
    }
}

static void walk_occ(VarTab *tab, VarNode *owner, const Type *ty,
                     SirVariance outer, SirVariance acc_life[],
                     SirVariance acc_type[], const TyHost *h) {
    const Type *u = norm_type(ty);
    uint32_t i;

    if (!u || outer == SV_BIV)
        return;
    switch (u->kind) {
    case TY_PARAM:
        add_type(owner, acc_type, u, outer);
        return;
    case TY_STR:
        add_life(owner, acc_life, u->rg, outer);
        return;
    case TY_REF: case TY_SLICE:
        add_life(owner, acc_life, u->rg, outer);
        walk_occ(tab, owner, u->elem, outer, acc_life, acc_type, h);
        return;
    case TY_MUT: case TY_SLICE_MUT:
        add_life(owner, acc_life, u->rg, outer);
        walk_occ(tab, owner, u->elem, variance_compose(outer, SV_INV),
                 acc_life, acc_type, h);
        return;
    case TY_OWN: case TY_GC: case TY_ARRAY:
        walk_occ(tab, owner, u->elem, outer, acc_life, acc_type, h);
        return;
    case TY_PTR:
        walk_occ(tab, owner, u->elem, variance_compose(outer, SV_INV),
                 acc_life, acc_type, h);
        return;
    case TY_TUPLE:
        for (i = 0; i < u->n; i++)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL, outer,
                     acc_life, acc_type, h);
        return;
    case TY_FN:
        for (i = 0; i < u->n; i++)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL,
                     variance_compose(outer, SV_CONTRA), acc_life, acc_type, h);
        walk_occ(tab, owner, u->elem, outer, acc_life, acc_type, h);
        return;
    case TY_ADT:
        walk_adt_occ(tab, owner, u, outer, acc_life, acc_type, h);
        return;
    case TY_DYN: {
        DynKind k = (DynKind)(u->aux & 3);

        /* dyn_ref/dyn_mut and dyn_own(R + a) are covariant in the lifetime;
         * erased payload arguments are invariant. */
        add_life(owner, acc_life, u->rg, outer);
        for (i = 0; i < u->n; i++)
            walk_occ(tab, owner, u->kids ? u->kids[i] : NULL,
                     variance_compose(outer, SV_INV), acc_life, acc_type, h);
        (void)k;
        return;
    }
    case TY_VEC: case TY_MASK:
        /* vec lanes are primitives; no region parameters occur here. */
        return;
    default:
        return;
    }
}

static void compute_decl(VarTab *tab, VarNode *owner, const TyHost *h,
                         TyCtx *tc, SirVariance *new_life,
                         SirVariance *new_type) {
    const Type *raw;
    uint32_t n, v, nv, i;

    for (i = 0; i < owner->nlife; i++)
        new_life[i] = SV_BIV;
    for (i = 0; i < owner->ntype; i++)
        new_type[i] = SV_BIV;
    if (!h || (!h->nfields && !h->nvariants))
        return;
    raw = ty_adt(tc, owner->decl, NULL, 0, NULL, 0, NULL, 0);
    n = h->nfields ? h->nfields(h->self, raw) : 0;
    for (i = 0; i < n; i++)
        walk_occ(tab, owner, raw_field(h, tc, owner->decl, i), SV_CO,
                 new_life, new_type, h);
    nv = h->nvariants ? h->nvariants(h->self, owner->decl) : 0;
    for (v = 0; v < nv; v++) {
        n = h->variant_nfields ? h->variant_nfields(h->self, raw, v) : 0;
        for (i = 0; i < n; i++)
            walk_occ(tab, owner, raw_vfield(h, tc, owner->decl, v, i), SV_CO,
                     new_life, new_type, h);
    }
}

static void tab_free(VarTab *t) {
    uint32_t i;

    for (i = 0; i < t->n; i++) {
        free(t->v[i].life);
        free(t->v[i].type);
    }
    free(t->v);
    t->v = NULL;
    t->n = t->cap = 0;
}

/* Compute root declaration variance; returns copies in out arrays. */
static void variance_compute_root(TyCtx *tc, const void *decl,
                                  uint32_t nlife, uint32_t ntype,
                                  SirVariance *out_life, uint32_t out_nlife,
                                  SirVariance *out_type, uint32_t out_ntype) {
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    VarTab tab;
    VarNode *root;
    uint32_t iter, i;
    SirVariance *nl, *nt;

    memset(&tab, 0, sizeof tab);
    root = tab_add(&tab, decl, nlife, ntype, h);
    collect_adt(&tab, tc, h, ty_adt(tc, decl, NULL, 0, NULL, 0, NULL, 0));
    {
        uint32_t maxl = 0, maxn = 0;

        for (i = 0; i < tab.n; i++) {
            if (tab.v[i].nlife > maxl)
                maxl = tab.v[i].nlife;
            if (tab.v[i].ntype > maxn)
                maxn = tab.v[i].ntype;
        }
        nl = maxl ? (SirVariance *)xcalloc(maxl, sizeof *nl) : NULL;
        nt = maxn ? (SirVariance *)xcalloc(maxn, sizeof *nt) : NULL;
    }

    for (iter = 0; iter < 64; iter++) {
        bool changed = false;

        for (i = 0; i < tab.n; i++) {
            VarNode *nd = &tab.v[i];
            uint32_t j;

            compute_decl(&tab, nd, h, tc, nl, nt);
            if (!h) {
                /* No TyHost: be conservative rather than assuming bivariance. */
                for (j = 0; j < nd->nlife; j++)
                    nl[j] = SV_INV;
                for (j = 0; j < nd->ntype; j++)
                    nt[j] = SV_INV;
            }
            for (j = 0; j < nd->nlife; j++) {
                SirVariance v = variance_join(nd->life[j], nl[j]);

                if (v != nd->life[j]) {
                    nd->life[j] = v;
                    changed = true;
                }
            }
            for (j = 0; j < nd->ntype; j++) {
                SirVariance v = variance_join(nd->type[j], nt[j]);

                if (nd->interior)
                    v = SV_INV;
                if (v != nd->type[j]) {
                    nd->type[j] = v;
                    changed = true;
                }
            }
        }
        if (!changed)
            break;
    }

    root = tab_find(&tab, decl);
    if (root) {
        for (i = 0; i < out_nlife; i++)
            out_life[i] = i < root->nlife ? root->life[i] : SV_BIV;
        for (i = 0; i < out_ntype; i++)
            out_type[i] = i < root->ntype ? root->type[i] : SV_BIV;
    }
    free(nl);
    free(nt);
    tab_free(&tab);
}

void variance_of_decl(TyCtx *tc, const void *decl, uint32_t nlife, uint32_t ntype,
                      SirVariance *life, SirVariance *type) {
    if (!tc || !decl)
        return;
    if (!life && !type)
        return;
    variance_compute_root(tc, decl, nlife, ntype,
                          life, life ? nlife : 0,
                          type, type ? ntype : 0);
}

void variance_of_adt(TyCtx *tc, const Type *adt,
                     SirVariance *life, uint32_t nlife,
                     SirVariance *type, uint32_t ntype) {
    SirVariance *fl = NULL, *ft = NULL;
    uint32_t i;

    if (!tc || !adt || adt->kind != TY_ADT || !adt->decl)
        return;
    if (adt->nrg)
        fl = (SirVariance *)xcalloc(adt->nrg, sizeof *fl);
    if (adt->n)
        ft = (SirVariance *)xcalloc(adt->n, sizeof *ft);
    variance_of_decl(tc, adt->decl, adt->nrg, adt->n, fl, ft);
    if (life)
        for (i = 0; i < nlife && i < adt->nrg; i++)
            life[i] = fl[i];
    if (type)
        for (i = 0; i < ntype && i < adt->n; i++)
            type[i] = ft[i];
    free(fl);
    free(ft);
}
