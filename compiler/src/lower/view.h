#ifndef SC_LOWER_VIEW_H
#define SC_LOWER_VIEW_H

/* The native slice's one read-only seam over typed HIR (Requirement 1).
   The emitter includes this header and nothing from sema/: every slot it
   reads has an lv_* accessor here.  These are pure reads; no accessor
   builds, rewrites or analyses anything.  See src/sema/hir_tydump.c for the
   existing consumer of the same fields. */

#include "base.h"
#include "syntax/ast.h"
#include "sema/hir.h"
#include "sema/hir_core.h"
#include "sema/types.h"

/* ---- unit ---- */

static inline const HirDef *const *lv_unit_items(const HirUnit *u, uint32_t *n) {
    if (!u) { if (n) *n = 0; return NULL; }
    if (n) *n = u->items.n;
    return (const HirDef *const *)u->items.v;
}

static inline const HirDef *const *lv_unit_hidden(const HirUnit *u, uint32_t *n) {
    if (!u) { if (n) *n = 0; return NULL; }
    if (n) *n = u->hidden.n;
    return (const HirDef *const *)u->hidden.v;
}

/* The unit has no name of its own; it is the module's name.  0 when the
   unit was built without a Module (the unit-test path). */
static inline Sym lv_unit_name(const HirUnit *u) {
    return (u && u->mod) ? u->mod->name : 0;
}

static inline bool lv_unit_test_mode(const HirUnit *u) {
    return u && u->test_mode;
}

/* ---- def ---- */

static inline DefKind lv_def_kind(const HirDef *d) {
    return d ? d->kind : DK_NONE;
}

static inline Sym lv_def_name(const HirDef *d) {
    return d ? d->name : 0;
}

static inline uint32_t lv_def_flags(const HirDef *d) {
    return d ? d->flags : 0;
}

static inline Pos lv_def_pos(const HirDef *d) {
    return d ? d->pos : (Pos){ 0, 0 };
}

static inline const HirUnit *lv_def_unit(const HirDef *d) {
    return d ? d->unit : NULL;
}

static inline const Type *lv_def_type(const HirDef *d) {
    return d ? d->ty : NULL;
}

/* A top-level const/var's initialiser, or NULL when it has none.  The checked
   constant value lives in HirDef.as.cnst.cval; the emitter lowers the
   expression form so the C text matches what the checker saw. */
static inline const HirExpr *lv_def_init(const HirDef *d) {
    return (d && (d->kind == DK_CONST || d->kind == DK_VAR))
        ? d->as.cnst.init : NULL;
}

const char *lv_def_text(const TyCtx *tc, const HirDef *d);   /* interned spelling, "" for none */
bool lv_def_is_generic(const HirDef *d);                     /* has type/const/lifetime parameters */
bool lv_unit_has_runtime_defs(const HirUnit *u);              /* defines a run-time fn/method/global */
bool lv_fn_needs_mono(const HirDef *d);                       /* type/const parameter: emitted per instantiation */

/* ---- fn ---- */

static inline const HirDef *const *lv_fn_params(const HirDef *fn, uint32_t *n) {
    if (!fn) { if (n) *n = 0; return NULL; }
    if (n) *n = fn->as.fn.params.n;
    return (const HirDef *const *)fn->as.fn.params.v;
}

/* `as.fn` is a member of HirDef's union, so every accessor of it has to know
   the def really is a function: reading `as.fn.body` off a struct def lands on
   `as.agg.align`, and a `pragma(align(N))` then makes the struct look like a
   function with a body (which is how the foreign-include scan used to SEGV).
   DK_CTFN and DK_FOREIGN_FN share the same fn payload. */
static inline bool lv_def_has_fn_payload(const HirDef *d) {
    DefKind k = lv_def_kind(d);

    return k == DK_FN || k == DK_CTFN || k == DK_METHOD ||
           k == DK_FOREIGN_FN;
}

/* The declared result type.  The typed HIR keeps it as an HirTy; the checked
   Type it elaborated to is the one the emitter spells. */
static inline const Type *lv_fn_result(const HirDef *fn) {
    return (lv_def_has_fn_payload(fn) && fn->as.fn.ret) ? fn->as.fn.ret->ty
                                                       : NULL;
}

static inline const HirBlock *lv_fn_body(const HirDef *fn) {
    return lv_def_has_fn_payload(fn) ? fn->as.fn.body : NULL;
}

static inline uint32_t lv_fn_flags2(const HirDef *fn) {
    return fn ? fn->flags2 : 0;
}

static inline const HirDef *lv_fn_self_def(const HirDef *fn) {
    return fn ? fn->as.fn.self_ty : NULL;
}

/* ---- block ---- */

static inline const HirStmt *const *lv_block_stmts(const HirBlock *b, uint32_t *n) {
    if (!b) { if (n) *n = 0; return NULL; }
    if (n) *n = b->stmts.n;
    return (const HirStmt *const *)b->stmts.v;
}

static inline const HirExpr *lv_block_tail(const HirBlock *b) {
    return b ? b->tail : NULL;
}

/* ---- ty ---- */

static inline TyKind lv_ty_kind(const Type *t) {
    return t ? (TyKind)t->kind : TY_ERR;
}

static inline PrimKind lv_ty_prim(const Type *t) {
    return t ? (PrimKind)t->prim : P_VOID;
}

static inline const Type *lv_ty_elem(const Type *t) {
    return t ? t->elem : NULL;
}

static inline const ConstTerm *lv_ty_len(const Type *t) {
    return t ? t->len : NULL;
}

static inline uint32_t lv_ty_tuple_n(const Type *t) {
    return (t && t->kind == TY_TUPLE) ? t->n : 0;
}

const Type *lv_ty_tuple_at(const Type *t, uint32_t i);    /* NULL out of range */
const void *lv_ty_adt_decl(const Type *t);                /* ADT/enum/union declaration */
const Type *const *lv_ty_args(const Type *t, uint32_t *n);/* ADT/dyn type arguments */
static inline uint32_t lv_ty_fn_nparams(const Type *t) {
    return (t && t->kind == TY_FN) ? t->n : 0;
}
const Type *lv_ty_fn_param(const Type *t, uint32_t i);
static inline const Type *lv_ty_fn_result(const Type *t) {
    return (t && t->kind == TY_FN) ? t->elem : NULL;
}
static inline bool lv_ty_fn_variadic(const Type *t) {
    return t && t->kind == TY_FN && (t->aux & FN_VARIADIC) != 0;
}
static inline uint16_t lv_ty_flags(const Type *t) {
    return t ? t->flags : TF_HAS_ERR;
}
bool lv_ty_is_ground(const Type *t);                     /* no var, param or error */
bool lv_ty_len_val(const Type *t, uint64_t *out);        /* CONST_VAL array length */

/* ---- expr ---- */

static inline uint32_t lv_expr_kind(const HirExpr *e) {
    return e ? e->kind : HX_ERR;
}

const Type *lv_expr_type(const HirExpr *e);   /* checked type; never NULL */
const Type *lv_ty_err(void);                  /* the TY_ERR sentinel it falls back to */

static inline const HirExpr *lv_expr_a(const HirExpr *e) { return e ? e->a : NULL; }
static inline const HirExpr *lv_expr_b(const HirExpr *e) { return e ? e->b : NULL; }
static inline const HirExpr *lv_expr_c(const HirExpr *e) { return e ? e->c : NULL; }

/* This HIR revision has only three operands (a, b, c); the fourth is kept in
   the interface for symmetry and always reads NULL. */
static inline const HirExpr *lv_expr_d(const HirExpr *e) { (void)e; return NULL; }

static inline uint32_t lv_expr_op(const HirExpr *e) { return e ? e->op : 0; }

static inline const HirExpr *const *lv_expr_list(const HirExpr *e, uint32_t *n) {
    if (!e) { if (n) *n = 0; return NULL; }
    if (n) *n = e->list.n;
    return (const HirExpr *const *)e->list.v;
}

static inline const HirDef *lv_expr_def(const HirExpr *e) { return e ? e->def : NULL; }
static inline Sym lv_expr_name(const HirExpr *e) { return e ? e->name : 0; }

static inline uint64_t lv_expr_u64(const HirExpr *e) {
    return e ? e->lit.u.i.mag : 0;
}
static inline int64_t lv_expr_int(const HirExpr *e) {
    return e ? (int64_t)e->lit.u.i.mag : 0;
}
bool lv_expr_int_signed(const HirExpr *e);                /* signedness of the literal's type */

static inline const char *lv_expr_float(const HirExpr *e) {
    return e ? e->lit.u.f.text : NULL;                    /* source text, emitted verbatim */
}
static inline const uint8_t *lv_expr_str(const HirExpr *e, size_t *n) {
    if (!e) { if (n) *n = 0; return NULL; }
    if (n) *n = e->lit.u.s.n;
    return e->lit.u.s.p;
}

static inline uint32_t lv_expr_char(const HirExpr *e) {
    return e ? e->lit.u.ch : 0;
}
static inline bool lv_expr_bool(const HirExpr *e) {
    return e ? e->lit.u.b : false;
}

const HirArm *lv_expr_arms(const HirExpr *e, uint32_t *n);   /* HX_MATCH arms */
/* The source position of an expression, so a runtime check can name the file,
   line and column of the access site. */
static inline Pos lv_expr_pos(const HirExpr *e) { return e ? e->pos : (Pos){ 0, 0 }; }
/* HX_BLOCK: the block a block expression carries.  The emitter needs it for
   if/match branches, which are block expressions in value position. */
static inline const HirBlock *lv_expr_block(const HirExpr *e) { return e ? e->block : NULL; }

/* True when a range expression was written with `..=` (NF_INCL on the AST
   node the HIR kept).  A `..` range returns false.  Used by the for-in
   emitter, which must pick `<` or `<=`; the flag lives only on the AST, so
   this accessor is the seam. */
static inline bool lv_expr_range_inclusive(const HirExpr *e) {
    return e && e->ast && (e->ast->flags & NF_INCL) != 0;
}


static inline const Sym *lv_expr_fnames(const HirExpr *e, uint32_t *n) {
    if (!e) { if (n) *n = 0; return NULL; }
    if (n) *n = e->list.n;                                 /* one name per field */
    return e->fnames;
}

const HirCore *lv_expr_core(const HirExpr *e);            /* HK_* payload, NULL for plain kinds */

/* HK_VIEW: the range bounds and direction the typer recorded.  A missing
   bound is an open end (`..hi` or `lo..`); the emitter substitutes 0 and the
   sequence length. */
static inline const HirExpr *lv_expr_view_lo(const HirExpr *e) {
    const HirCore *c = lv_expr_core(e);

    return (c && e->kind == HK_VIEW) ? c->u.view.lo : NULL;
}
static inline const HirExpr *lv_expr_view_hi(const HirExpr *e) {
    const HirCore *c = lv_expr_core(e);

    return (c && e->kind == HK_VIEW) ? c->u.view.hi : NULL;
}
static inline bool lv_expr_view_inclusive(const HirExpr *e) {
    const HirCore *c = lv_expr_core(e);

    return c && e->kind == HK_VIEW && c->u.view.inclusive;
}
/* HK_COERCE: the coercion kind and its operand, for the emitted float/int
   boundary conversions (n24's CO_STR_FROM_C included). */
static inline uint32_t lv_expr_co_kind(const HirExpr *e) {
    const HirCore *c = lv_expr_core(e);

    return (c && e->kind == HK_COERCE) ? (uint32_t)c->u.coerce.co_kind
                                        : (uint32_t)CO_NONE;
}
static inline const HirExpr *lv_expr_co_operand(const HirExpr *e) {
    const HirCore *c = lv_expr_core(e);

    return (c && e->kind == HK_COERCE) ? c->u.coerce.operand : NULL;
}

/* ---- stmt ---- */

static inline uint32_t lv_stmt_kind(const HirStmt *st) {
    return st ? st->kind : HS_OTHER;
}
static inline const HirExpr *lv_stmt_init(const HirStmt *st) { return st ? st->init : NULL; }
static inline const HirExpr *lv_stmt_cond(const HirStmt *st) { return st ? st->e : NULL; }
/* HS_FOR: `init` is the HIR statement of the init clause (see lv_for_init),
   `e` the condition, `then` the body and `step` the HIR statement of the
   C-style step (`for (a; b; c)`).  A for-in loop has def != NULL and no
   step.  The step is a statement because the AST spells it as one. */
static inline const HirStmt *lv_stmt_step(const HirStmt *st) {
    return (st && st->kind == HS_FOR) ? st->step : NULL;
}
static inline uint32_t lv_stmt_op(const HirStmt *st) { return st ? st->op : 0; }

/* HS_FOR stores its C-style init statement in the init slot as HirStmt*. */
static inline const HirStmt *lv_for_init(const HirStmt *st) {
    return st ? (const HirStmt *)(const void *)st->init : NULL;
}

static inline const HirBlock *lv_stmt_body(const HirStmt *st) { return st ? st->then : NULL; }
static inline const HirBlock *lv_stmt_then(const HirStmt *st) { return st ? st->then : NULL; }
static inline const HirBlock *lv_stmt_els(const HirStmt *st) { return st ? st->els : NULL; }

static inline const HirStmt *const *lv_stmt_list(const HirStmt *st, uint32_t *n) {
    if (!st || !st->kids) { if (n) *n = 0; return NULL; }
    if (n) *n = st->kids->n;
    return (const HirStmt *const *)st->kids->v;
}

static inline const HirDef *lv_stmt_def(const HirStmt *st) { return st ? st->def : NULL; }
static inline const HirDef *lv_stmt_label(const HirStmt *st) { return st ? st->def : NULL; }
static inline const HirPat *lv_stmt_pat(const HirStmt *st) { return st ? st->pat : NULL; }

/* ---- pat ---- */

static inline uint32_t lv_pat_kind(const HirPat *p) { return p ? p->kind : HP_ERR; }
static inline const HirDef *lv_pat_def(const HirPat *p) { return p ? p->def : NULL; }
static inline const HirExpr *lv_pat_lit(const HirPat *p) { return p ? p->lit : NULL; }
static inline const HirExpr *lv_pat_lit2(const HirPat *p) { return p ? p->lit2 : NULL; }
static inline const Type *lv_pat_type(const HirPat *p) { return p ? p->ty : NULL; }
static inline uint32_t lv_pat_n(const HirPat *p) { return p ? p->n : 0; }
const HirPat *lv_pat_kid(const HirPat *p, uint32_t i);   /* NULL out of range */
/* HP_VARIANT's def is a DK_VARIANT item; these read its tag and discriminant
   without exposing HirDef.as.variant to the emitter. */
static inline uint32_t lv_def_variant_tag(const HirDef *d) {
    return (d && d->kind == DK_VARIANT) ? d->as.variant.tag : 0;
}
static inline bool lv_def_variant_disc(const HirDef *d, uint64_t *out) {
    if (!d || d->kind != DK_VARIANT || !d->as.variant.has_disc)
        return false;
    if (out)
        *out = d->as.variant.disc;
    return true;
}
static inline const Sym *lv_pat_fields(const HirPat *p, uint32_t *n) {
    if (!p) { if (n) *n = 0; return NULL; }
    if (n) *n = p->n;
    return p->fnames;
}

#endif
