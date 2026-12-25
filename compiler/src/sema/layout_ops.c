#include "sema/typer.h"

#include <string.h>

#include "sema/enum_under.h"
#include "sema/hir.h"
#include "sema/types.h"

/* the LayoutTypeOps adapter over Type and TyHost. The lowerer owns
   the layout rules; this file only answers structural questions. Anything the
   type layer cannot decide (a type parameter, a vector/mask, a failed type, a
   non-constant length) is answered as NULL/0/false rather than guessed. */

static const Type *prune(const void *ty) { return ty_prune(ty); }

static uint32_t adt_flags(TyCtx *tc, const Type *t) {
    const TyHost *h = tyctx_host(tc);

    return (h && h->flags) ? h->flags(h->self, t->decl, NULL) : 0;
}

static bool is_closure(const Type *t) {
    const Type *e = t->elem ? ty_prune(t->elem) : NULL;

    return e && e->kind == TY_FN;
}

static LayoutKind lop_kind(void *cx, const void *ty) {
    const Type *t = prune(ty);
    uint32_t f;

    if (!t)
        return LK_OPAQUE;
    switch (t->kind) {
    case TY_PRIM:
        return t->prim == P_VOID ? LK_VOID : LK_PRIM;
    case TY_STR:
        return LK_STR;
    case TY_PTR: case TY_CONST:
        return LK_PTR;
    case TY_REF: case TY_MUT:
        /* A non-escaping closure `ref((A) -> R)` is the two-pointer C struct
           { fn_ptr, env_ptr } of language.md §9.5, not one data pointer. */
        return is_closure(t) ? LK_CLOSURE : LK_PTR;
    case TY_OWN: case TY_GC:
        return is_closure(t) ? LK_CLOSURE : LK_PTR;
    case TY_SLICE: case TY_SLICE_MUT:
        return LK_SLICE;
    case TY_ARRAY:
        return LK_ARRAY;
    case TY_TUPLE:
        return LK_TUPLE;
    case TY_FN:
        return LK_FNPTR;
    case TY_ADT:
        f = adt_flags(cx, t);
        if (f & ADF_STRUCT)
            return LK_STRUCT;
        if (f & ADF_UNION)
            return LK_UNION;
        if (f & ADF_ENUM)
            return LK_ENUM;
        return LK_OPAQUE;
    case TY_DYN:
        return LK_DYN;
    case TY_VEC:
        return LK_VEC;
    case TY_MASK:
        return LK_MASK;
    default:
        return LK_OPAQUE;
    }
}

static PrimKind lop_prim(void *cx, const void *ty) {
    const Type *t = prune(ty);

    if (!t)
        return P_VOID;
    if (t->kind == TY_PRIM)
        return (PrimKind)t->prim;
    /* Q200: layout_type asks `prim` for an enum's declared underlying type
       (`enum E: T`); P_VOID is "no: T", so the by-count tag rule applies. */
    if (t->kind == TY_ADT)
        return enum_under_prim_type(tyctx_host(cx), t);
    return P_VOID;
}

static const void *lop_elem(void *cx, const void *ty) {
    const Type *t = prune(ty);

    (void)cx;
    if (!t)
        return NULL;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC:
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
    case TY_ARRAY: case TY_VEC:
        return t->elem;
    default:
        return NULL;
    }
}

static bool lop_array_len(void *cx, const void *ty, uint64_t *out) {
    const Type *t = prune(ty);

    (void)cx;
    if (!t || !out || (t->kind != TY_ARRAY && t->kind != TY_VEC && t->kind != TY_MASK))
        return false;
    if (!t->len || t->len->k != CONST_VAL)
        return false;
    *out = t->len->val;
    return true;
}

static bool adt_is_aggr(TyCtx *tc, const Type *t) {
    return t->kind == TY_ADT && (adt_flags(tc, t) & (ADF_STRUCT | ADF_UNION));
}

static uint32_t lop_nfields(void *cx, const void *ty) {
    const Type *t = prune(ty);
    const TyHost *h;

    if (!t)
        return 0;
    if (t->kind == TY_TUPLE)
        return t->n;
    if (!adt_is_aggr(cx, t))
        return 0;
    h = tyctx_host(cx);
    return (h && h->nfields) ? h->nfields(h->self, t) : 0;
}

static const void *lop_field(void *cx, const void *ty, uint32_t i) {
    const Type *t = prune(ty);
    const TyHost *h;

    if (!t)
        return NULL;
    if (t->kind == TY_TUPLE)
        return i < t->n ? t->kids[i] : NULL;
    if (!adt_is_aggr(cx, t))
        return NULL;
    if (t->decl) {
        const HirDef *ad = (const HirDef *)t->decl;
        if ((ad->kind == DK_STRUCT || ad->kind == DK_UNION) &&
            i < ad->as.agg.fields.n && (ad->as.agg.fields.v[i]->flags & DF_GHOST))
            return ty_prim(cx, P_VOID);
    }
    h = tyctx_host(cx);
    return (h && h->field) ? h->field(h->self, t, i) : NULL;
}

static uint32_t lop_nvariants(void *cx, const void *ty) {
    const Type *t = prune(ty);
    const TyHost *h;

    if (!t || t->kind != TY_ADT || !(adt_flags(cx, t) & ADF_ENUM))
        return 0;
    h = tyctx_host(cx);
    return (h && h->nvariants) ? h->nvariants(h->self, t->decl) : 0;
}

static const void *lop_variant_payload(void *cx, const void *ty, uint32_t v) {
    const Type *t = prune(ty);
    const TyHost *h;
    const Type **kids;
    uint32_t n;

    if (!t || t->kind != TY_ADT || !(adt_flags(cx, t) & ADF_ENUM))
        return NULL;
    h = tyctx_host(cx);
    if (!h || !h->variant_nfields || !h->variant_field)
        return NULL;
    n = h->variant_nfields(h->self, t, v);
    if (n == 0)
        return NULL;
    if (n == 1)
        return h->variant_field(h->self, t, v, 0);
    kids = arena_alloc(tyctx_arena(cx), (size_t)n * sizeof *kids);
    for (uint32_t i = 0; i < n; i++) {
        kids[i] = h->variant_field(h->self, t, v, i);
        if (!kids[i])
            return NULL;
    }
    return ty_tuple(cx, kids, n);
}

static uint32_t lop_pragmas(void *cx, const void *ty) {
    const Type *t = prune(ty);
    const TyHost *h;

    if (!t || t->kind != TY_ADT)
        return 0;
    h = tyctx_host(cx);
    if (!h || !h->pragmas)
        return 0;
    return h->pragmas(h->self, t->decl) & (LP_PACKED | LP_ALIGN);
}

static uint64_t lop_align_req(void *cx, const void *ty) {
    const Type *t = prune(ty);
    const TyHost *h;

    if (!t || t->kind != TY_ADT)
        return 0;
    h = tyctx_host(cx);
    return (h && h->align) ? h->align(h->self, t->decl) : 0;
}

static bool lop_closure_owned(void *cx, const void *ty) {
    const Type *t = prune(ty);

    (void)cx;
    if (!t || !is_closure(t))
        return false;
    return t->kind == TY_OWN || t->kind == TY_GC;
}

/* `Atomic(T)` embeds the thread binding's opaque sc_atomicN_t storage
   (spec/lib/atomic.md §9); the layout is the max-aligned storage union, not
   the width-8 `val` field the source spells. */
static bool lop_atomic_value(void *cx, const void *ty) {
    const Type *t = prune(ty);
    const TyHost *h;
    Sym nm;
    const char *s;

    if (!t || t->kind != TY_ADT || !t->decl || t->n != 1 || !t->kids)
        return false;
    h = tyctx_host(cx);
    if (!h || !h->name)
        return false;
    nm = h->name(h->self, t->decl);
    s = nm ? tyctx_sym_str(cx, nm) : NULL;
    return s && strcmp(s, "Atomic") == 0;
}

/* The entry points never vary; the context does, and every entry point gets it
   as `cx`. One mutable table with a shared `cx` made the adapter a
   last-caller-wins singleton: a second TyCtx rebound the table the first one
   was holding, so a layout question asked for the first context was answered
   through the second one's host. Hand out a copy per context, in that
   context's arena, so a caller may keep the pointer for its lifetime. */
static const LayoutTypeOps ops_kind = {
    .cx = NULL,
    .kind = lop_kind,
    .prim = lop_prim,
    .elem = lop_elem,
    .array_len = lop_array_len,
    .nfields = lop_nfields,
    .field = lop_field,
    .nvariants = lop_nvariants,
    .variant_payload = lop_variant_payload,
    .pragmas = lop_pragmas,
    .align_req = lop_align_req,
    .closure_owned = lop_closure_owned,
    .atomic_value = lop_atomic_value,
};

const LayoutTypeOps *tc_layout_ops(TyCtx *tc) {
    LayoutTypeOps *ops;

    if (!tc)
        return NULL;
    ops = arena_alloc(tyctx_arena(tc), sizeof *ops);
    *ops = ops_kind;
    ops->cx = tc;
    return ops;
}
