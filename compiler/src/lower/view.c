#include "lower/view.h"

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
    case DK_FOREIGN_FN: return d->as.fn.gen.params.n > 0;
    default:            return false;
    }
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

/* A typed-HIR node must carry the type the checker gave it.  If it does not,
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
