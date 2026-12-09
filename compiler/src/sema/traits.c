#include "sema/traits.h"

#include "sema/tyintern.h"

static uint32_t adt_flags(TyCtx *tc, const Type *t) {
    const TyHost *h = tyctx_host(tc);

    if (!h || !h->flags)
        return 0;
    return h->flags(h->self, t->decl, NULL);
}

static bool param_q(TyCtx *tc, const Type *t, ParamQ q) {
    void *self = NULL;
    ParamOracle f = tyctx_param_oracle(tc, &self);

    return f && f(self, t, q);
}

typedef bool (*TyPred)(TyCtx *tc, const Type *t);

static bool ty_copy(TyCtx *tc, const Type *t);
static bool ty_zeroable(TyCtx *tc, const Type *t);
static bool ty_drop(TyCtx *tc, const Type *t);

static bool fields_all(TyCtx *tc, const TyHost *h, const Type *t, TyPred pred) {
    uint32_t n;

    if (!h->nfields || !h->field)
        return false;
    n = h->nfields(h->self, t);
    for (uint32_t i = 0; i < n; i++)
        if (!pred(tc, h->field(h->self, t, i)))
            return false;
    return true;
}

static bool variant_all(TyCtx *tc, const TyHost *h, const Type *t, uint32_t v,
                        TyPred pred) {
    uint32_t n;

    if (!h->variant_nfields || !h->variant_field)
        return false;
    n = h->variant_nfields(h->self, t, v);
    for (uint32_t i = 0; i < n; i++)
        if (!pred(tc, h->variant_field(h->self, t, v, i)))
            return false;
    return true;
}

static bool fields_any(TyCtx *tc, const TyHost *h, const Type *t, TyPred pred) {
    uint32_t n;

    if (!h->nfields || !h->field)
        return false;
    n = h->nfields(h->self, t);
    for (uint32_t i = 0; i < n; i++)
        if (pred(tc, h->field(h->self, t, i)))
            return true;
    return false;
}

static bool variant_any(TyCtx *tc, const TyHost *h, const Type *t, uint32_t v,
                        TyPred pred) {
    uint32_t n;

    if (!h->variant_nfields || !h->variant_field)
        return false;
    n = h->variant_nfields(h->self, t, v);
    for (uint32_t i = 0; i < n; i++)
        if (pred(tc, h->variant_field(h->self, t, v, i)))
            return true;
    return false;
}

static bool adt_copy(TyCtx *tc, const Type *t) {
    uint32_t f = adt_flags(tc, t);
    const TyHost *h;

    if (f & (ADF_NO_COPY | ADF_HAS_DROP | ADF_OPAQUE | ADF_HELD))
        return false;
    h = tyctx_host(tc);
    if (!h)
        return false;
    if (f & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;

        for (uint32_t v = 0; v < nv; v++)
            if (!variant_all(tc, h, t, v, ty_copy))
                return false;
        return true;
    }
    return fields_all(tc, h, t, ty_copy);
}

static bool ty_copy(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return true;
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_STR:
    case TY_PTR:
    case TY_GC:
    case TY_REF:
    case TY_SLICE:
    case TY_FN:
    case TY_VEC:
    case TY_MASK:
        return true;
    case TY_CONST:
        return ty_copy(tc, t->elem);
    case TY_OWN:
    case TY_MUT:
    case TY_SLICE_MUT:
        return false;
    case TY_DYN:
        return (t->aux & 3) == DYN_REF;
    case TY_PARAM:
        return param_q(tc, t, PQ_COPY);
    case TY_ARRAY:
        return ty_copy(tc, t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (!ty_copy(tc, t->kids[i]))
                return false;
        return true;
    case TY_ADT:
        return adt_copy(tc, t);
    case TY_VAR:
    case TY_COUNT:
    default:
        return false;
    }
}

static bool enum_disc_used(const TyHost *h, const Type *t, uint32_t nv) {
    uint64_t bits;

    if (!h->variant_disc)
        return false;
    for (uint32_t v = 0; v < nv; v++)
        if (h->variant_disc(h->self, t->decl, v, &bits))
            return true;
    return false;
}

static bool adt_zeroable(TyCtx *tc, const Type *t) {
    uint32_t f = adt_flags(tc, t);
    const TyHost *h;

    if (f & (ADF_HELD | ADF_INTRINSIC_ZEROABLE))
        return true;
    if (f & (ADF_HAS_DROP | ADF_OPAQUE))
        return false;
    h = tyctx_host(tc);
    if (!h)
        return false;
    if (!(f & ADF_ENUM))
        return fields_all(tc, h, t, ty_zeroable);
    {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;
        uint64_t cur = 0;

        if (!nv)
            return false;
        if (enum_disc_used(h, t, nv)) {
            for (uint32_t v = 0; v < nv; v++) {
                uint64_t bits;

                if (h->variant_disc(h->self, t->decl, v, &bits))
                    cur = bits;
                if (cur == 0 && variant_all(tc, h, t, v, ty_zeroable))
                    return true;
                cur++;
            }
            return false;
        }
        return variant_all(tc, h, t, 0, ty_zeroable);
    }
}

static bool ty_zeroable(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_STR:
    case TY_PTR:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_VEC:
    case TY_MASK:
        return true;
    case TY_CONST:
        return ty_zeroable(tc, t->elem);
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_GC:
    case TY_FN:
    case TY_DYN:
    case TY_VAR:
        return false;
    case TY_PARAM:
        return param_q(tc, t, PQ_ZEROABLE);
    case TY_ARRAY:
        return ty_zeroable(tc, t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (!ty_zeroable(tc, t->kids[i]))
                return false;
        return true;
    case TY_ADT:
        return adt_zeroable(tc, t);
    case TY_COUNT:
    default:
        return false;
    }
}

static bool adt_drop(TyCtx *tc, const Type *t) {
    uint32_t f = adt_flags(tc, t);
    const TyHost *h;

    if (f & ADF_HAS_DROP)
        return true;
    if (f & (ADF_HELD | ADF_OPAQUE))
        return false;
    h = tyctx_host(tc);
    if (!h)
        return false;
    if (f & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;

        for (uint32_t v = 0; v < nv; v++)
            if (variant_any(tc, h, t, v, ty_drop))
                return true;
        return false;
    }
    return fields_any(tc, h, t, ty_drop);
}

static bool ty_drop(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_OWN:
        return true;
    case TY_DYN:
        return (t->aux & 3) == DYN_OWN;
    case TY_PARAM:
        return param_q(tc, t, PQ_NEEDS_DROP);
    case TY_ARRAY:
        return ty_drop(tc, t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (ty_drop(tc, t->kids[i]))
                return true;
        return false;
    case TY_ADT:
        return adt_drop(tc, t);
    case TY_ERR:
    case TY_PRIM:
    case TY_STR:
    case TY_PTR:
    case TY_CONST:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_FN:
    case TY_VEC:
    case TY_MASK:
    case TY_VAR:
    case TY_COUNT:
    default:
        return false;
    }
}

static const Type *zero_blame(TyCtx *tc, const Type *t);

static const Type *fields_blame(TyCtx *tc, const TyHost *h, const Type *t) {
    uint32_t n;

    if (!h->nfields || !h->field)
        return NULL;
    n = h->nfields(h->self, t);
    for (uint32_t i = 0; i < n; i++) {
        const Type *b = zero_blame(tc, h->field(h->self, t, i));

        if (b)
            return b;
    }
    return NULL;
}

static const Type *variant_blame(TyCtx *tc, const TyHost *h, const Type *t, uint32_t v) {
    uint32_t n;

    if (!h->variant_nfields || !h->variant_field)
        return NULL;
    n = h->variant_nfields(h->self, t, v);
    for (uint32_t i = 0; i < n; i++) {
        const Type *b = zero_blame(tc, h->variant_field(h->self, t, v, i));

        if (b)
            return b;
    }
    return NULL;
}

static const Type *adt_blame(TyCtx *tc, const Type *t) {
    uint32_t f = adt_flags(tc, t);
    const TyHost *h = tyctx_host(tc);

    if (!h)
        return t;
    if (f & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;
        uint64_t cur = 0;

        if (enum_disc_used(h, t, nv)) {
            for (uint32_t v = 0; v < nv; v++) {
                uint64_t bits;

                if (h->variant_disc(h->self, t->decl, v, &bits))
                    cur = bits;
                if (cur == 0) {
                    const Type *b = variant_blame(tc, h, t, v);

                    return b ? b : t;
                }
                cur++;
            }
            return t;
        }
        if (nv) {
            const Type *b = variant_blame(tc, h, t, 0);

            if (b)
                return b;
        }
        return t;
    }
    {
        const Type *b = fields_blame(tc, h, t);

        return b ? b : t;
    }
}

static const Type *zero_blame(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t || ty_zeroable(tc, t))
        return NULL;
    switch (t->kind) {
    case TY_ARRAY:
    case TY_CONST: {
        const Type *b = zero_blame(tc, t->elem);

        return b ? b : t;
    }
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++) {
            const Type *b = zero_blame(tc, t->kids[i]);

            if (b)
                return b;
        }
        return t;
    case TY_ADT:
        return adt_blame(tc, t);
    default:
        return t;
    }
}

bool ty_is_copy(TyCtx *tc, const Type *t) { return ty_copy(tc, t); }

bool ty_is_zeroable(TyCtx *tc, const Type *t) { return ty_zeroable(tc, t); }

const Type *ty_zeroable_blame(TyCtx *tc, const Type *t) {
    if (ty_zeroable(tc, t))
        return NULL;
    return zero_blame(tc, t);
}

bool ty_needs_drop(TyCtx *tc, const Type *t) { return ty_drop(tc, t); }
