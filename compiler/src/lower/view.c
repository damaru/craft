#include "lower/view.h"

#include <string.h>

/* Accessors that read more than one field, or that need a fallback, live
   here; the pure one-field readers are static inline in view.h. */

const char *lv_def_text(const TyCtx *tc, const HirDef *d) {
    if (!d || !d->name || !tc)
        return "";
    return tyctx_sym_str(tc, d->name);
}

bool lv_def_is_generic(const HirDef *d) {
    if (!d)
        return false;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:      return d->as.agg.gen.params.n > 0;
    case DK_ENUM:       return d->as.en.gen.params.n > 0;
    case DK_ALIAS:      return d->as.alias.gen.params.n > 0;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: {
        uint32_t i;

        if (d->as.fn.gen.params.n > 0)
            return true;
        /* The written `fn f(T: type, x: T)` form lists its compile-time
           parameters in the value parameter list (hir_build_fn keeps them as
           DK_TPARAM/DK_CPARAM/DK_LPARAM), so the generic section is empty
           while the function is generic all the same. */
        for (i = 0; i < d->as.fn.params.n; i++) {
            DefKind k = d->as.fn.params.v[i] ? d->as.fn.params.v[i]->kind
                                             : DK_NONE;

            if (k == DK_TPARAM || k == DK_CPARAM || k == DK_LPARAM)
                return true;
        }
        return false;
    }
    default:            return false;
    }
}

/* A unit that carries run-time definitions: a function or method with a
   body, or a global with an initial value. The compiler-provided prelude
   and interface units (std/meta, std/target) have none; the toolchain's
   real units (std/error, std/encoding) do, and a build must compile and
   link them like user units. */
bool lv_fn_needs_mono(const HirDef *d);

bool lv_unit_has_runtime_defs(const HirUnit *u) {
    uint32_t n = 0, i;
    const HirDef *const *v = lv_unit_items(u, &n);

    for (i = 0; i < n; i++) {
        const HirDef *d = v[i];

        if (!d)
            continue;
        if ((d->kind == DK_FN || d->kind == DK_METHOD) &&
            d->as.fn.body != NULL &&
            !(u->mod && u->mod->root &&
              strcmp(u->mod->root, "prelude") == 0 &&
              lv_fn_needs_mono(d)))
            return true;
        if ((d->kind == DK_CONST || d->kind == DK_VAR) &&
            d->as.cnst.init != NULL)
            return true;
    }
    return false;
}

/* A function or method whose C definition depends on a type or const
   parameter, so it is emitted per instantiation and not as one definition.
   A lifetime parameter is erased in C: `fn f(a: lifetime, x: ref(a, T))` is
   an ordinary function with one pointer parameter. */
bool lv_fn_needs_mono(const HirDef *d) {
    uint32_t i;

    if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
        return false;
    for (i = 0; i < d->as.fn.gen.params.n; i++)
        if (d->as.fn.gen.params.v[i] &&
            d->as.fn.gen.params.v[i]->kind != DK_LPARAM)
            return true;
    for (i = 0; i < d->as.fn.params.n; i++) {
        DefKind k = d->as.fn.params.v[i] ? d->as.fn.params.v[i]->kind : DK_NONE;

        if (k == DK_TPARAM || k == DK_CPARAM)
            return true;
    }
    return false;
}

const Type *lv_ty_tuple_at(const Type *t, uint32_t i) {
    if (!t || t->kind != TY_TUPLE || !t->kids || i >= t->n)
        return NULL;
    return t->kids[i];
}

const void *lv_ty_adt_decl(const Type *t) {
    if (!t || (t->kind != TY_ADT && t->kind != TY_DYN))
        return NULL;
    return t->decl;
}

const Type *const *lv_ty_args(const Type *t, uint32_t *n) {
    if (!t || (t->kind != TY_ADT && t->kind != TY_DYN) || !t->kids) {
        if (n) *n = 0;
        return NULL;
    }
    if (n) *n = t->n;
    return t->kids;
}

const Type *lv_ty_fn_param(const Type *t, uint32_t i) {
    if (!t || t->kind != TY_FN || !t->kids || i >= t->n)
        return NULL;
    return t->kids[i];
}

bool lv_ty_is_ground(const Type *t) {
    if (!t)
        return false;
    if (t->kind == TY_ERR || t->kind == TY_VAR || t->kind == TY_PARAM)
        return false;
    return (t->flags & (TF_HAS_VAR | TF_HAS_PARAM | TF_HAS_ERR)) == 0;
}

bool lv_ty_len_val(const Type *t, uint64_t *out) {
    const ConstTerm *len = t ? t->len : NULL;

    if (!len || len->k != CONST_VAL)
        return false;
    if (out)
        *out = len->val;
    return true;
}

/* A typed-HIR node must carry the type the checker gave it. If it does not,
   the view returns this sentinel rather than NULL so the emitter can keep
   walking and report the construct; the sentinel is read-only and shared. */
static const Type lv_err_ty = { .kind = TY_ERR, .flags = TF_HAS_ERR, .shape = &lv_err_ty };

const Type *lv_ty_err(void) {
    return &lv_err_ty;
}

const Type *lv_expr_type(const HirExpr *e) {
    return (e && e->ty) ? e->ty : lv_ty_err();
}

bool lv_expr_int_signed(const HirExpr *e) {
    return ty_is_signed(lv_expr_type(e));
}

const HirArm *lv_expr_arms(const HirExpr *e, uint32_t *n) {
    if (!e || e->kind != HX_MATCH) {
        if (n) *n = 0;
        return NULL;
    }
    if (n) *n = e->narms;
    return e->arms;
}

const HirCore *lv_expr_core(const HirExpr *e) {
    return e ? hir_core(e) : NULL;
}

const HirPat *lv_pat_kid(const HirPat *p, uint32_t i) {
    if (!p || !p->kids || i >= p->n)
        return NULL;
    return p->kids[i];
}
