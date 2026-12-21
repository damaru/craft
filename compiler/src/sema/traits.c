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
static bool ty_plain(TyCtx *tc, const Type *t);
static bool gc_carry(TyCtx *tc, const Type *t);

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

/* A field of a cinclude'd C struct may be a C function-pointer callback: an
   all-zero (null) callback table is a valid C value, so such fields are
   Zeroable even though a SafeC function value is not (Q52). */
static bool cinc_field_zeroable(TyCtx *tc, const Type *ft) {
    ft = ty_prune(ft);
    if (!ft)
        return false;
    if (ft->kind == TY_FN)
        return true;
    if (ft->kind == TY_CONST || ft->kind == TY_ARRAY)
        return cinc_field_zeroable(tc, ft->elem);
    return ty_zeroable(tc, ft);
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
    if (!(f & ADF_ENUM) && (f & ADF_CINCLUDE)) {
        uint32_t n = h->nfields ? h->nfields(h->self, t) : 0;

        for (uint32_t i = 0; i < n; i++)
            if (!cinc_field_zeroable(tc, h->field(h->self, t, i)))
                return false;
        return true;
    }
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
    if ((f & ADF_CINCLUDE) && !(f & ADF_ENUM)) {
        uint32_t n = h->nfields ? h->nfields(h->self, t) : 0;

        for (uint32_t i = 0; i < n; i++) {
            const Type *ft = h->field(h->self, t, i);

            if (!cinc_field_zeroable(tc, ft)) {
                const Type *b = zero_blame(tc, ft);

                return b ? b : ft;
            }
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

/* Plain(T) (ISS-682): the structural marker of the inert value types an
   untagged union may hold - no borrow, no lifetime, no GC handle, no `Drop`
   (hence Copy).  Every leaf is a primitive, a raw pointer or a function
   pointer; arrays, tuples, const and vec types inherit it from their
   elements, and an ADT is plain when it is Copy, needs no drop, is not
   GC-carrying and all its fields (variant payloads) are plain. */
static bool plain_fields_all(TyCtx *tc, const TyHost *h, const Type *t) {
    uint32_t n;

    if (!h->nfields || !h->field)
        return false;
    n = h->nfields(h->self, t);
    for (uint32_t i = 0; i < n; i++)
        if (!ty_plain(tc, h->field(h->self, t, i)))
            return false;
    return true;
}

static bool adt_plain(TyCtx *tc, const Type *t) {
    uint32_t f = adt_flags(tc, t);
    const TyHost *h;

    if (f & (ADF_NO_COPY | ADF_HAS_DROP | ADF_OPAQUE | ADF_HELD | ADF_GC_CARRYING))
        return false;
    if (ty_drop(tc, t) || gc_carry(tc, t))
        return false;
    h = tyctx_host(tc);
    if (!h)
        return false;
    if (f & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;

        for (uint32_t v = 0; v < nv; v++)
            if (!variant_all(tc, h, t, v, ty_plain))
                return false;
        return true;
    }
    return plain_fields_all(tc, h, t);
}

static bool ty_plain(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_PTR:
    case TY_FN:
    case TY_MASK:
        return true;
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
    case TY_GC:
    case TY_DYN:
    case TY_OWN:
    case TY_VAR:
        return false;
    case TY_CONST:
    case TY_ARRAY:
    case TY_VEC:
        return ty_plain(tc, t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (!ty_plain(tc, t->kids[i]))
                return false;
        return true;
    case TY_PARAM:
        return param_q(tc, t, PQ_PLAIN);
    case TY_ADT:
        return adt_plain(tc, t);
    case TY_COUNT:
    default:
        return false;
    }
}

bool ty_is_plain(TyCtx *tc, const Type *t) { return ty_plain(tc, t); }

bool ty_is_copy(TyCtx *tc, const Type *t) { return ty_copy(tc, t); }

bool ty_is_zeroable(TyCtx *tc, const Type *t) { return ty_zeroable(tc, t); }

const Type *ty_zeroable_blame(TyCtx *tc, const Type *t) {
    if (ty_zeroable(tc, t))
        return NULL;
    return zero_blame(tc, t);
}

bool ty_needs_drop(TyCtx *tc, const Type *t) { return ty_drop(tc, t); }

static bool elem_same(const Type *a, const Type *b) {
    if (a == b)
        return true;
    return a && b && a->shape && a->shape == b->shape;
}

static bool adt_gc(TyCtx *tc, const Type *t) {
    static const void *seen[64];
    static uint32_t nseen = 0;
    uint32_t f = adt_flags(tc, t);
    const TyHost *h;
    bool res = false;

    if (f & ADF_GC_CARRYING)
        return true;
    for (uint32_t i = 0; i < nseen; i++)
        if (seen[i] == t->decl)
            return false;
    h = tyctx_host(tc);
    if (!h || nseen >= 64)
        return false;
    seen[nseen++] = t->decl;
    if (f & ADF_ENUM) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;

        for (uint32_t v = 0; v < nv; v++)
            if (variant_any(tc, h, t, v, gc_carry)) {
                res = true;
                break;
            }
    } else {
        res = fields_any(tc, h, t, gc_carry);
    }
    nseen--;
    return res;
}

static bool gc_carry(TyCtx *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_GC:
        return true;
    case TY_CONST:
    case TY_ARRAY:
    case TY_VEC:
    case TY_OWN:
        /* An `own(gc(T))` value holds a `gc` handle and is boxed, stored or
           traced exactly like the handle it contains (memory.md §GC). */
        return gc_carry(tc, t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (gc_carry(tc, t->kids[i]))
                return true;
        return false;
    case TY_ADT:
        return adt_gc(tc, t);
    default:
        return false;
    }
}

bool ty_is_gc_carrying(TyCtx *tc, const Type *t) { return gc_carry(tc, t); }

bool ty_is_castable_plain_enum(TyCtx *tc, const Type *t) {
    uint32_t f, nv;
    const TyHost *h;

    t = ty_prune(t);
    if (!t || t->kind != TY_ADT)
        return false;
    f = adt_flags(tc, t);
    if (!(f & ADF_ENUM))
        return false;
    h = tyctx_host(tc);
    if (!h || !h->nvariants || !h->variant_nfields)
        return false;
    nv = h->nvariants(h->self, t->decl);
    if (!nv)
        return false;
    for (uint32_t v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

static bool borrow_like(const Type *t) {
    return t->kind == TY_OWN || t->kind == TY_REF || t->kind == TY_MUT;
}

enum CastClass cast_class(TyCtx *tc, const Type *from, const Type *to) {
    from = ty_prune(from);
    to = ty_prune(to);
    if (!from || !to)
        return CAST_NONE;
    if (from->kind == TY_ERR || to->kind == TY_ERR)
        return CAST_INT_INT;
    if (from->kind == TY_PTR && to->kind == TY_PTR) {
        const Type *fe = from->elem, *te = to->elem;

        if (te && te->kind == TY_CONST && elem_same(fe, te->elem))
            return CAST_PTR_ADD_CONST;
        if (elem_same(fe, te))
            return CAST_PTR_ADD_CONST;
        return CAST_UNSAFE;
    }
    if (from->kind == TY_GC && to->kind == TY_OWN)
        return elem_same(from->elem, to->elem) ? CAST_UNSAFE : CAST_NONE;
    if (from->kind == TY_PTR && (ty_is_int(to) || borrow_like(to)))
        return CAST_UNSAFE;
    if ((ty_is_int(from) || borrow_like(from)) && to->kind == TY_PTR)
        return CAST_UNSAFE;
    if (from->kind == TY_FN && (to->kind == TY_FN || to->kind == TY_PTR || ty_is_int(to)))
        return CAST_UNSAFE;
    if ((from->kind == TY_PTR || ty_is_int(from)) && to->kind == TY_FN)
        return CAST_UNSAFE;
    if (ty_is_int(from)) {
        if (ty_is_int(to))
            return CAST_INT_INT;
        if (ty_is_float(to))
            return CAST_INT_FLOAT;
        if (ty_is_prim(to, P_CHAR))
            return ty_is_prim(from, P_U8) ? CAST_U8_CHAR : CAST_INT_CHAR;
        return CAST_NONE;
    }
    if (ty_is_float(from)) {
        if (ty_is_float(to))
            return CAST_FLOAT_FLOAT;
        if (ty_is_int(to))
            return CAST_FLOAT_INT;
        return CAST_NONE;
    }
    if (ty_is_prim(from, P_BOOL))
        return ty_is_int(to) ? CAST_BOOL_INT : CAST_NONE;
    if (ty_is_prim(from, P_CHAR))
        return ty_is_int(to) ? CAST_CHAR_INT : CAST_NONE;
    if (from->kind == TY_ADT && ty_is_castable_plain_enum(tc, from))
        return ty_is_int(to) ? CAST_ENUM_INT : CAST_NONE;
    return CAST_NONE;
}
