#include "lower/ctype.h"

#include <stdio.h>
#include <string.h>

#include "lower/ctype_int.h"
#include "sema/hir.h"
#include "sema/typer.h"

/* M6c1 type ordering (D5): forward tags first, then definitions in by-value
   dependency order.  Pointer, borrow, owner, slice and function-pointer edges
   need only the forward declaration and are not dependencies. */

static const TyHost *host_of(Cw *w) {
    TyCtx *tc = w ? cw_tyctx(w) : NULL;

    return tc ? tyctx_host(tc) : NULL;
}
static bool omit_ty(Cw *w, const Type *t) {
    const TyHost *h = host_of(w);
    const Type *p = t ? ty_prune(t) : NULL;

    if (!p || (p->kind == TY_PRIM && p->prim == P_VOID))
        return true;
    if (h && h->flags && p->kind == TY_ADT && p->decl)
        return (h->flags(h->self, p->decl, NULL) & ADF_HELD) != 0;
    return false;
}

static bool ensure_rec(Cw *w, const Type *t, int depth);

/* Visit the by-value aggregate dependencies of one type. */
static bool ensure_deps(Cw *w, const Type *t, int depth) {
    const TyHost *h = host_of(w);
    uint32_t i, n = 0, nv, v;

    if (!t || depth > 128)
        return false;
    switch (t->kind) {
    case TY_ADT: {
        uint32_t f = (h && h->flags && t->decl) ? h->flags(h->self, t->decl, NULL) : 0;

        if (f & (ADF_STRUCT | ADF_UNION)) {
            n = h->nfields ? h->nfields(h->self, t) : 0;
            for (i = 0; i < n; i++) {
                const Type *ft = h->field ? h->field(h->self, t, i) : NULL;

                if (!omit_ty(w, ft) && !ensure_rec(w, ft, depth + 1))
                    return false;
            }
        } else if (f & ADF_ENUM) {
            nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;
            for (v = 0; v < nv; v++) {
                uint32_t nf = h->variant_nfields ? h->variant_nfields(h->self, t, v) : 0;

                for (i = 0; i < nf; i++) {
                    const Type *ft = h->variant_field ? h->variant_field(h->self, t, v, i) : NULL;

                    if (!omit_ty(w, ft) && !ensure_rec(w, ft, depth + 1))
                        return false;
                }
            }
        }
        return true;
    }
    case TY_ARRAY:
        return ensure_rec(w, t->elem, depth + 1);
    case TY_TUPLE:
        for (i = 0; i < t->n; i++)
            if (!omit_ty(w, t->kids[i]) && !ensure_rec(w, t->kids[i], depth + 1))
                return false;
        return true;
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (!ensure_rec(w, t->kids[i], depth + 1))
                return false;
        return ensure_rec(w, t->elem, depth + 1);
    default:
        return true;                   /* pointers, borrows, slices, str, prims */
    }
}

static const char *order_active[128];
static int n_order_active;

static bool order_active_has(const char *tag) {
    int i;

    for (i = 0; i < n_order_active; i++)
        if (strcmp(order_active[i], tag) == 0)
            return true;
    return false;
}

static bool ensure_rec(Cw *w, const Type *t, int depth) {
    const Type *p = t ? ty_prune(t) : NULL;
    const char *tag;
    char key[512];

    if (!w || !p || depth > 128)
        return false;
    switch (p->kind) {
    case TY_STR:
        cty_agg_str(w);
        return true;
    case TY_ARRAY:
        return cty_agg_array(w, p) != NULL;
    case TY_SLICE:
    case TY_SLICE_MUT:
        return cty_agg_slice(w, p) != NULL;
    case TY_TUPLE:
        if (!cty_agg_tuple(w, p))
            return false;
        return ensure_deps(w, p, depth + 1);
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_PTR: {
        const Type *e = p->elem ? ty_prune(p->elem) : NULL;

        if (e && e->kind == TY_FN && p->kind != TY_PTR)
            return cty_agg_closure(w, p) != NULL;
        if (e && e->kind == TY_ADT) {
            const char *etag = cty_adt_tag(w, e);
            if (etag && order_active_has(etag))
                return true;           /* pointer/owner back-edge: forward decl suffices */
        }
        return e ? ensure_rec(w, e, depth + 1) : true;
    }
    case TY_ADT: {
        const HirDef *d = (const HirDef *)(const void *)p->decl;

        tag = cty_adt_tag(w, p);
        if (!tag)
            return false;
        if (d && (d->flags & DF_CINCLUDE) != 0) {
            snprintf(key, sizeof key, "cty:active:%s", tag);
            if (!cw_once_shared(w, key))
                return true;
            cty_layout_checks(w, p, tag);
            return true;               /* the header supplies the definition */
        }
        if (order_active_has(tag)) {
            cw_printf(w, CW_TYPES,
                      "/* E600-slice: recursive aggregate definition %s is not representable in C */\n",
                      tag);
            return false;
        }
        snprintf(key, sizeof key, "cty:active:%s", tag);
        if (!cw_once_shared(w, key))
            return true;               /* already processed */
        if (n_order_active < (int)(sizeof order_active / sizeof order_active[0]))
            order_active[n_order_active++] = tag;
        cty_agg_forward(w, p, tag);
        if (!ensure_deps(w, p, depth + 1) || !cty_agg_body(w, p, tag)) {
            if (n_order_active > 0)
                n_order_active--;
            return false;
        }
        cty_layout_checks(w, p, tag);
        if (n_order_active > 0)
            n_order_active--;
        return true;
    }
    default:
        return true;
    }
}

bool cty_order_ensure(Cw *w, const Type *t) {
    return ensure_rec(w, t, 0);
}

bool cty_order_roots(Cw *w, const Type *const *roots, size_t n) {
    size_t i;

    if (!w)
        return false;
    /* Forward declarations first: a pointer cycle needs the tag before either
       definition is written. */
    for (i = 0; i < n; i++) {
        const Type *t = roots[i] ? ty_prune(roots[i]) : NULL;
        const char *tag;

        if (!t)
            continue;
        if (t->kind == TY_ARRAY || t->kind == TY_SLICE || t->kind == TY_SLICE_MUT ||
            t->kind == TY_TUPLE || t->kind == TY_STR) {
            (void)cty_order_ensure(w, t);   /* wrappers get their own forward */
            continue;
        }
        if (t->kind == TY_OWN || t->kind == TY_GC || t->kind == TY_REF || t->kind == TY_MUT) {
            const Type *e = t->elem ? ty_prune(t->elem) : NULL;

            if (e && e->kind == TY_FN) {
                (void)cty_order_ensure(w, t);
                continue;
            }
            continue;
        }
        if (t->kind == TY_ADT) {
            const HirDef *d = (const HirDef *)(const void *)t->decl;

            tag = cty_adt_tag(w, t);
            if (tag && !(d && (d->flags & DF_CINCLUDE) != 0))
                cty_agg_forward(w, t, tag);
        }
    }
    for (i = 0; i < n; i++) {
        const Type *t = roots[i] ? ty_prune(roots[i]) : NULL;

        if (t && !ensure_rec(w, t, 0))
            return false;
    }
    return true;
}
