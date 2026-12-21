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
#include "sema/cinclude.h"
#include "sir/sir.h"
#include "sir/tyview.h"
#include "check/sig.h"

/* ---- unit ---- */

static inline const HirDef *const *lv_h_unit_items(const HirUnit *u, uint32_t *n) {
    if (!u) { if (n) *n = 0; return NULL; }
    if (n) *n = u->items.n;
    return (const HirDef *const *)u->items.v;
}

static inline const HirDef *const *lv_h_unit_hidden(const HirUnit *u, uint32_t *n) {
    if (!u) { if (n) *n = 0; return NULL; }
    if (n) *n = u->hidden.n;
    return (const HirDef *const *)u->hidden.v;
}

/* The unit has no name of its own; it is the module's name.  0 when the
   unit was built without a Module (the unit-test path). */
static inline Sym lv_h_unit_name(const HirUnit *u) {
    return (u && u->mod) ? u->mod->name : 0;
}

static inline bool lv_h_unit_test_mode(const HirUnit *u) {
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

static inline uint32_t lv_h_stmt_kind(const HirStmt *st) {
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
static inline const HirDef *const *lv_def_variants(const HirDef *d, uint32_t *n) {
    if (!d || d->kind != DK_ENUM) { if (n) *n = 0; return NULL; }
    if (n) *n = d->as.en.variants.n;
    return (const HirDef *const *)d->as.en.variants.v;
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

/* ============================================================================
 * SIR view over merged M3/M4/M5 (M6c1 c01; D2).
 *
 * The mapping from the merged headers to the lv_ names is:
 *
 *   SirUnit    -> lv_unit_*      bodies, statics, test items, imports,
 *                                cinclude records and foreign declarations;
 *                                lv_unit_items/hidden/name/test_mode also
 *                                accept a SirUnit (through its HirUnit).
 *   SirBody    -> lv_body_*      local count/type, parameter count, return
 *                                type, block count, signature, flags.
 *   SirBlock   -> lv_block_*     statement count, statement i, terminator.
 *   SirStmt    -> lv_stmt_*      kind (ST_*), flags, origin, place, rvalue,
 *                                drop kind and target, storage local/id.
 *   SirTerm    -> lv_term_*      kind (TM_*), goto target, switch discriminant
 *                                and cases, call, trap kind/message.
 *   SirPlace   -> lv_place_*     base (PB_*), local/global id, projections;
 *   SirProj    -> lv_place_proj_* and lv_proj_* (PJ_* kind, index, key, type).
 *   SirOperand -> lv_operand_*   kind (SO_*), flags, place, type, constant;
 *                                lv_const is the constant of an operand.
 *   SirRvalue  -> lv_rvalue_*    kind (RV_*), sub-kind, type, operands, place,
 *                                loan, traced flag, closure index.
 *   SirCallee  -> lv_callee_*    kind (CL_*), def, signature, intrinsic id,
 *                                type arguments, function value, flags.
 *   SirTerm.u.call -> lv_call_*  callee kind/def/type arguments, arguments,
 *                                destination place, next block (target),
 *                                signature, intrinsic, flags.
 *   SirOrigin  -> lv_origin_*    Pos, HIR id, expression pointer, defer copy,
 *                                exit edge.
 *
 * Kind enumerators are the merged SIR ones: TM_*, ST_*, SO_*, SB_*, SCK_*,
 * SAG_*, CL_*, RV_*, PJ_*, PB_*, STK_* and IN_*.  The M5 headers spell the
 * call terminator as SirTerm.u.call; SirCall aliases SirTerm so the M6c1
 * interfaces that name SirCall take the call terminator directly.
 * ========================================================================== */

typedef SirTerm SirCall;   /* merged SIR has no separate SirCall struct */

/* ---- SIR origin ---- */

static inline Pos lv_origin_pos(const SirOrigin *o) {
    return o ? o->pos : (Pos){ 0, 0 };
}
static inline HirId lv_origin_hir(const SirOrigin *o) { return o ? o->hir : SIR_NONE; }
static inline const struct HirExpr *lv_origin_expr(const SirOrigin *o) {
    return o ? o->hexpr : NULL;
}
static inline uint32_t lv_origin_defer(const SirOrigin *o) {
    return o ? o->defer : SIR_NONE;
}
static inline uint8_t lv_origin_edge(const SirOrigin *o) { return o ? o->edge : 0; }

/* ---- SirUnit ---- */

static inline const HirUnit *lv_s_unit_hir(const SirUnit *u) { return u ? u->unit : NULL; }

static inline uint32_t lv_unit_nbodies(const SirUnit *u) { return u ? u->nbodies : 0; }
static inline const SirBody *lv_unit_body(const SirUnit *u, uint32_t i) {
    return (u && i < u->nbodies) ? u->bodies[i] : NULL;
}
static inline const SirBody *const *lv_unit_bodies(const SirUnit *u, uint32_t *n) {
    if (n) *n = u ? u->nbodies : 0;
    return u ? (const SirBody *const *)u->bodies : NULL;
}
static inline const struct BodyFacts *lv_unit_body_facts(const SirUnit *u, uint32_t i) {
    return (u && i < u->nbodies && u->facts) ? u->facts[i] : NULL;
}

/* Top-level statics (const/var items) in declaration order. */
static inline bool lv_def_is_static(const HirDef *d) {
    return d && (d->kind == DK_CONST || d->kind == DK_VAR) && !(d->flags & DF_FOREIGN);
}
static inline bool lv_def_is_test(const HirDef *d) { return d && d->kind == DK_TEST; }
static inline bool lv_def_is_foreign(const HirDef *d) {
    if (!d) return false;
    return d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE ||
           (d->kind == DK_FOREIGN_FN) || (d->kind == DK_FOREIGN_TYPE) ||
           ((d->flags & (DF_FOREIGN | DF_CINCLUDE)) != 0);
}
static inline bool lv_def_is_cinclude(const HirDef *d) {
    return d && (d->flags & DF_CINCLUDE) != 0;
}
static inline const char *lv_def_cname(const HirDef *d) {
    if (!d)
        return NULL;
    if (d->kind == DK_FOREIGN_FN)
        return d->as.fn.cname;
    return d->cname;
}

static inline uint32_t lv_unit_nstatics(const SirUnit *u) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, n = 0;
    if (!hu) return 0;
    for (i = 0; i < hu->items.n; i++)
        if (lv_def_is_static(hu->items.v[i])) n++;
    return n;
}
static inline uint32_t lv_unit_static_count(const SirUnit *u) { return lv_unit_nstatics(u); }
static inline const HirDef *lv_unit_static(const SirUnit *u, uint32_t idx) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, k = 0;
    if (!hu) return NULL;
    for (i = 0; i < hu->items.n; i++) {
        const HirDef *d = hu->items.v[i];
        if (!lv_def_is_static(d)) continue;
        if (k == idx) return d;
        k++;
    }
    return NULL;
}

static inline uint32_t lv_unit_ntests(const SirUnit *u) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, n = 0;
    if (!hu) return 0;
    for (i = 0; i < hu->items.n; i++)
        if (lv_def_is_test(hu->items.v[i])) n++;
    return n;
}
static inline uint32_t lv_unit_test_item_count(const SirUnit *u) { return lv_unit_ntests(u); }
static inline const HirDef *lv_unit_test_item(const SirUnit *u, uint32_t idx) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, k = 0;
    if (!hu) return NULL;
    for (i = 0; i < hu->items.n; i++) {
        const HirDef *d = hu->items.v[i];
        if (!lv_def_is_test(d)) continue;
        if (k == idx) return d;
        k++;
    }
    return NULL;
}

static inline uint32_t lv_unit_nforeigns(const SirUnit *u) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, n = 0;
    if (!hu) return 0;
    for (i = 0; i < hu->items.n; i++)
        if (lv_def_is_foreign(hu->items.v[i])) n++;
    return n;
}
static inline uint32_t lv_unit_foreign_count(const SirUnit *u) { return lv_unit_nforeigns(u); }
static inline const HirDef *lv_unit_foreign(const SirUnit *u, uint32_t idx) {
    const HirUnit *hu = lv_s_unit_hir(u);
    uint32_t i, k = 0;
    if (!hu) return NULL;
    for (i = 0; i < hu->items.n; i++) {
        const HirDef *d = hu->items.v[i];
        if (!lv_def_is_foreign(d)) continue;
        if (k == idx) return d;
        k++;
    }
    return NULL;
}
/* The header a foreign declaration came from: for a translated cinclude
   declaration the def carries DF_CINCLUDE and the unit's cinclude records
   list the headers in source order; hand-written foreign declarations have
   no header (NULL). */
static inline const char *lv_foreign_header(const SirUnit *u, const HirDef *d) {
    const HirUnit *hu = lv_s_unit_hir(u);
    if (!d || !lv_def_is_cinclude(d) || !hu || hu->ncincs == 0) return NULL;
    return hu->cincs[0].name;
}

static inline uint32_t lv_unit_nimports(const SirUnit *u) {
    const HirUnit *hu = lv_s_unit_hir(u);
    return hu ? hu->nimports : 0;
}
static inline uint32_t lv_unit_import_count(const SirUnit *u) { return lv_unit_nimports(u); }
static inline const ImportRec *lv_unit_import(const SirUnit *u, uint32_t i) {
    const HirUnit *hu = lv_s_unit_hir(u);
    return (hu && i < hu->nimports) ? &hu->imports[i] : NULL;
}
static inline const Module *lv_import_mod(const ImportRec *r) { return r ? r->mod : NULL; }
static inline Sym lv_import_alias(const ImportRec *r) { return r ? r->alias : 0; }
static inline bool lv_import_is_cinclude(const ImportRec *r) { return r && r->cinc; }
static inline Pos lv_import_pos(const ImportRec *r) { return r ? r->pos : (Pos){0,0}; }

static inline uint32_t lv_unit_ncincs(const SirUnit *u) {
    const HirUnit *hu = lv_s_unit_hir(u);
    return hu ? hu->ncincs : 0;
}
static inline uint32_t lv_unit_cinc_count(const SirUnit *u) { return lv_unit_ncincs(u); }
static inline const CincRec *lv_unit_cinc(const SirUnit *u, uint32_t i) {
    const HirUnit *hu = lv_s_unit_hir(u);
    return (hu && i < hu->ncincs) ? &hu->cincs[i] : NULL;
}
static inline const char *lv_cinc_name(const CincRec *r) { return r ? r->name : NULL; }
static inline bool lv_cinc_quoted(const CincRec *r) { return r ? r->quoted : false; }

/* Generic dispatch for the lv_unit_* names shared by the HIR view (native
   slice) and the SIR view (M6c1). */
static inline const HirDef *const *lv_s_unit_items(const SirUnit *u, uint32_t *n) {
    return lv_h_unit_items(u ? u->unit : NULL, n);
}
static inline const HirDef *const *lv_s_unit_hidden(const SirUnit *u, uint32_t *n) {
    return lv_h_unit_hidden(u ? u->unit : NULL, n);
}
static inline Sym lv_s_unit_name(const SirUnit *u) {
    return lv_h_unit_name(u ? u->unit : NULL);
}
static inline bool lv_s_unit_test_mode(const SirUnit *u) {
    return lv_h_unit_test_mode(u ? u->unit : NULL);
}

#define lv_unit_items(x, n) \
    _Generic((x), const SirUnit *: lv_s_unit_items, SirUnit *: lv_s_unit_items, \
                  const HirUnit *: lv_h_unit_items, HirUnit *: lv_h_unit_items, \
                  default: lv_h_unit_items)((x), (n))
#define lv_unit_hidden(x, n) \
    _Generic((x), const SirUnit *: lv_s_unit_hidden, SirUnit *: lv_s_unit_hidden, \
                  const HirUnit *: lv_h_unit_hidden, HirUnit *: lv_h_unit_hidden, \
                  default: lv_h_unit_hidden)((x), (n))
#define lv_unit_name(x) \
    _Generic((x), const SirUnit *: lv_s_unit_name, SirUnit *: lv_s_unit_name, \
                  const HirUnit *: lv_h_unit_name, HirUnit *: lv_h_unit_name, \
                  default: lv_h_unit_name)(x)
#define lv_unit_test_mode(x) \
    _Generic((x), const SirUnit *: lv_s_unit_test_mode, SirUnit *: lv_s_unit_test_mode, \
                  const HirUnit *: lv_h_unit_test_mode, HirUnit *: lv_h_unit_test_mode, \
                  default: lv_h_unit_test_mode)(x)

/* ---- SirBody ---- */

static inline uint32_t lv_body_nlocals(const SirBody *b) { return b ? b->nlocals : 0; }
static inline const SirLocalDecl *lv_body_local(const SirBody *b, uint32_t i) {
    return (b && i < b->nlocals) ? &b->locals[i] : NULL;
}
static inline SirTy lv_body_local_ty(const SirBody *b, uint32_t i) {
    return (b && i < b->nlocals) ? b->locals[i].ty : NULL;
}
static inline Sym lv_body_local_name(const SirBody *b, uint32_t i) {
    return (b && i < b->nlocals) ? b->locals[i].name : 0;
}
static inline uint16_t lv_body_local_flags(const SirBody *b, uint32_t i) {
    return (b && i < b->nlocals) ? b->locals[i].flags : 0;
}
static inline Pos lv_body_local_pos(const SirBody *b, uint32_t i) {
    return (b && i < b->nlocals) ? b->locals[i].pos : (Pos){0,0};
}
static inline uint32_t lv_body_nargs(const SirBody *b) { return b ? b->nargs : 0; }
static inline uint32_t lv_body_param_count(const SirBody *b) { return lv_body_nargs(b); }
static inline uint32_t lv_body_local_count(const SirBody *b) { return lv_body_nlocals(b); }
static inline SirTy lv_body_local_type(const SirBody *b, uint32_t i) { return lv_body_local_ty(b, i); }
static inline SirTy lv_body_ret_ty(const SirBody *b) {
    if (!b) return NULL;
    if (b->nlocals > 0 && (b->locals[0].flags & LF_RET) != 0) return b->locals[0].ty;
    if (b->sig) return b->sig->ret;
    return b->nlocals > 0 ? b->locals[0].ty : NULL;
}
static inline const struct SirSig *lv_body_sig(const SirBody *b) { return b ? b->sig : NULL; }
static inline const TyView *lv_body_tyview(const SirBody *b) { return b ? b->tv : NULL; }
static inline uint32_t lv_body_nblocks(const SirBody *b) { return b ? b->nblocks : 0; }
static inline uint32_t lv_body_block_count(const SirBody *b) { return lv_body_nblocks(b); }
static inline SirTy lv_body_return_type(const SirBody *b) { return lv_body_ret_ty(b); }
static inline SirTy lv_body_ret_type(const SirBody *b) { return lv_body_ret_ty(b); }
static inline SirBlock lv_body_entry(const SirBody *b) { return b ? b->entry : SIR_NONE; }
static inline uint32_t lv_body_flags(const SirBody *b) { return b ? b->flags : 0; }
static inline Sym lv_body_name(const SirBody *b) { return b ? b->name : 0; }
static inline HirId lv_body_decl(const SirBody *b) { return b ? b->decl : SIR_NONE; }
static inline Pos lv_body_pos(const SirBody *b) { return b ? b->pos : (Pos){0,0}; }
static inline uint32_t lv_body_nclosures(const SirBody *b) { return b ? b->nclosures : 0; }
static inline const SirBody *lv_body_closure(const SirBody *b, uint32_t i) {
    return (b && i < b->nclosures) ? b->closures[i] : NULL;
}

/* ---- SirBlock ---- */

static inline const SirBlockData *lv_block_data(const SirBody *b, SirBlock blk) {
    return (b && blk != SIR_NONE && blk < b->nblocks) ? &b->blocks[blk] : NULL;
}
static inline uint32_t lv_block_nstmt(const SirBody *b, SirBlock blk) {
    const SirBlockData *d = lv_block_data(b, blk);
    return d ? d->nstmt : 0;
}
static inline uint32_t lv_block_nstmts(const SirBody *b, SirBlock blk) {
    return lv_block_nstmt(b, blk);
}
static inline const SirStmt *lv_block_stmt(const SirBody *b, SirBlock blk, uint32_t i) {
    const SirBlockData *d = lv_block_data(b, blk);
    return (d && i < d->nstmt) ? &d->stmt[i] : NULL;
}
static inline const SirTerm *lv_block_term(const SirBody *b, SirBlock blk) {
    const SirBlockData *d = lv_block_data(b, blk);
    return d ? &d->term : NULL;
}
static inline uint8_t lv_block_flags(const SirBody *b, SirBlock blk) {
    const SirBlockData *d = lv_block_data(b, blk);
    return d ? d->flags : 0;
}
static inline SirPt lv_block_first(const SirBody *b, SirBlock blk) {
    const SirBlockData *d = lv_block_data(b, blk);
    return d ? d->first : SIR_NONE;
}
static inline uint32_t lv_block_stmt_count(const SirBody *b, SirBlock blk) {
    return lv_block_nstmt(b, blk);
}
static inline const SirStmt *lv_block_stmt_at(const SirBody *b, SirBlock blk, uint32_t i) {
    return lv_block_stmt(b, blk, i);
}
static inline const SirTerm *lv_block_terminator(const SirBody *b, SirBlock blk) {
    return lv_block_term(b, blk);
}

/* ---- SirStmt ---- */

static inline uint8_t lv_s_stmt_kind(const SirStmt *s) {
    return s ? s->kind : (uint8_t)0xFF;
}
static inline uint8_t lv_stmt_flags(const SirStmt *s) { return s ? s->flags : 0; }
static inline const SirOrigin *lv_stmt_origin(const SirStmt *s) { return s ? &s->org : NULL; }
static inline const SirPlace *lv_stmt_assign_dst(const SirStmt *s) {
    return (s && s->kind == ST_ASSIGN) ? &s->u.assign.dst : NULL;
}
static inline const SirRvalue *lv_stmt_rvalue(const SirStmt *s) {
    return (s && s->kind == ST_ASSIGN) ? &s->u.assign.rv : NULL;
}
static inline const SirPlace *lv_stmt_place(const SirStmt *s) {
    if (!s) return NULL;
    if (s->kind == ST_DROP) return &s->u.drop.place;
    if (s->kind == ST_ASSIGN) return &s->u.assign.dst;
    return &s->u.place;
}
static inline const SirPlace *lv_stmt_drop_place(const SirStmt *s) {
    return (s && s->kind == ST_DROP) ? &s->u.drop.place : NULL;
}
static inline uint8_t lv_stmt_drop_kind(const SirStmt *s) {
    return (s && s->kind == ST_DROP) ? s->u.drop.dk : 0;
}
static inline SirLocal lv_stmt_local(const SirStmt *s) {
    return s ? s->u.local : SIR_NONE;
}
static inline uint32_t lv_stmt_id(const SirStmt *s) { return s ? s->u.id : 0; }

#define lv_stmt_kind(x) \
    _Generic((x), const SirStmt *: lv_s_stmt_kind, SirStmt *: lv_s_stmt_kind, \
                  const HirStmt *: lv_h_stmt_kind, HirStmt *: lv_h_stmt_kind, \
                  default: lv_h_stmt_kind)(x)

/* ---- SirRvalue ---- */

static inline uint8_t lv_rvalue_kind(const SirRvalue *rv) {
    return rv ? rv->kind : (uint8_t)0xFF;
}
static inline uint8_t lv_rvalue_sub(const SirRvalue *rv) { return rv ? rv->sub : 0; }
static inline SirTy lv_rvalue_ty(const SirRvalue *rv) { return rv ? rv->ty : NULL; }
static inline uint32_t lv_rvalue_nops(const SirRvalue *rv) { return rv ? rv->n : 0; }
static inline const SirOperand *lv_rvalue_op(const SirRvalue *rv, uint32_t i) {
    return (rv && i < rv->n) ? &rv->ops[i] : NULL;
}
static inline const SirPlace *lv_rvalue_place(const SirRvalue *rv) {
    return rv ? &rv->place : NULL;
}
static inline SirLoan lv_rvalue_loan(const SirRvalue *rv) { return rv ? rv->loan : SIR_NONE; }
static inline bool lv_rvalue_traced(const SirRvalue *rv) { return rv && rv->traced != 0; }
static inline uint32_t lv_rvalue_closure(const SirRvalue *rv) { return rv ? rv->closure : 0; }

/* ---- SirPlace / SirProj ---- */

static inline uint8_t lv_place_base(const SirPlace *p) { return p ? p->base : 0; }
static inline uint32_t lv_place_id(const SirPlace *p) { return p ? p->id : 0; }
static inline bool lv_place_is_local(const SirPlace *p) { return p && p->base == PB_LOCAL; }
static inline bool lv_place_is_global(const SirPlace *p) { return p && p->base == PB_GLOBAL; }
static inline uint32_t lv_place_nproj(const SirPlace *p) { return p ? p->nproj : 0; }
static inline uint32_t lv_place_proj_count(const SirPlace *p) { return lv_place_nproj(p); }
static inline bool lv_place_local(const SirPlace *p) { return lv_place_is_local(p); }
static inline uint32_t lv_place_local_id(const SirPlace *p) {
    return (p && p->base == PB_LOCAL) ? p->id : SIR_NONE;
}
static inline const SirProj *lv_place_proj(const SirPlace *p, uint32_t i) {
    return (p && i < p->nproj) ? &p->proj[i] : NULL;
}
static inline uint8_t lv_place_proj_kind(const SirPlace *p, uint32_t i) {
    const SirProj *pr = lv_place_proj(p, i);
    return pr ? pr->kind : (uint8_t)0xFF;
}
static inline uint32_t lv_place_proj_index(const SirPlace *p, uint32_t i) {
    const SirProj *pr = lv_place_proj(p, i);
    return pr ? pr->idx : 0;
}
static inline SirLocal lv_place_proj_operand(const SirPlace *p, uint32_t i) {
    const SirProj *pr = lv_place_proj(p, i);
    return pr ? pr->key : SIR_NONE;
}
static inline SirTy lv_place_proj_ty(const SirPlace *p, uint32_t i) {
    const SirProj *pr = lv_place_proj(p, i);
    return pr ? pr->ty : NULL;
}
static inline uint8_t lv_proj_kind(const SirProj *pr) { return pr ? pr->kind : (uint8_t)0xFF; }
static inline uint32_t lv_proj_index(const SirProj *pr) { return pr ? pr->idx : 0; }
static inline SirLocal lv_proj_key(const SirProj *pr) { return pr ? pr->key : SIR_NONE; }
static inline SirTy lv_proj_ty(const SirProj *pr) { return pr ? pr->ty : NULL; }
static inline uint8_t lv_proj_flags(const SirProj *pr) { return pr ? pr->flags : 0; }
static inline bool lv_proj_unchecked(const SirProj *pr) { return pr && (pr->flags & PJF_UNCHECKED) != 0; }

/* ---- SirOperand / constants ---- */

static inline uint8_t lv_operand_kind(const SirOperand *o) {
    return o ? o->kind : (uint8_t)0xFF;
}
static inline uint8_t lv_operand_flags(const SirOperand *o) { return o ? o->flags : 0; }
static inline const SirPlace *lv_operand_place(const SirOperand *o) {
    return o ? &o->place : NULL;
}
static inline SirTy lv_operand_ty(const SirOperand *o) { return o ? o->ty : NULL; }
static inline SirConst lv_operand_const(const SirOperand *o) { return o ? o->k : NULL; }
static inline const struct ConstTerm *lv_operand_cterm(const SirOperand *o) { return o ? o->cterm : NULL; }
static inline SirConst lv_const(const SirOperand *o) { return lv_operand_const(o); }

/* ---- SirCallee ---- */

static inline uint8_t lv_callee_kind(const SirCallee *c) {
    return c ? c->kind : (uint8_t)0xFF;
}
static inline HirId lv_callee_decl(const SirCallee *c) { return c ? c->decl : SIR_NONE; }
static inline const HirDef *lv_callee_def(const SirCallee *c) { return c ? c->def : NULL; }
static inline const struct SirSig *lv_callee_sig(const SirCallee *c) {
    return c ? c->sig : NULL;
}
static inline uint32_t lv_callee_ntargs(const SirCallee *c) { return c ? c->ntargs : 0; }
static inline SirTy lv_callee_targ(const SirCallee *c, uint32_t i) {
    return (c && i < c->ntargs) ? c->targs[i] : NULL;
}
static inline uint32_t lv_callee_ncargs(const SirCallee *c) { return c ? c->ncargs : 0; }
static inline const struct ConstTerm *lv_callee_carg(const SirCallee *c, uint32_t i) {
    return (c && i < c->ncargs) ? c->cargs[i] : NULL;
}
static inline const SirOperand *lv_callee_fnval(const SirCallee *c) {
    return c ? &c->fnval : NULL;
}
static inline uint16_t lv_callee_intrinsic(const SirCallee *c) {
    return c ? c->intrinsic : (uint16_t)0;
}
static inline bool lv_callee_is_unsafe(const SirCallee *c) { return c && c->is_unsafe != 0; }
static inline bool lv_callee_diverges(const SirCallee *c) { return c && c->diverges != 0; }

/* ---- SirTerm ---- */

static inline uint8_t lv_term_kind(const SirTerm *t) {
    return t ? t->kind : (uint8_t)0xFF;
}
static inline const SirOrigin *lv_term_origin(const SirTerm *t) { return t ? &t->org : NULL; }
static inline uint8_t lv_term_flags(const SirTerm *t) { return t ? t->flags : 0; }
static inline SirBlock lv_term_goto_target(const SirTerm *t) {
    return (t && t->kind == TM_GOTO) ? t->u.go : SIR_NONE;
}
static inline const SirOperand *lv_term_switch_discr(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? &t->u.sw.discr : NULL;
}
static inline uint32_t lv_term_switch_ncase(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.ncase : 0;
}
static inline const SirCase *lv_term_switch_case(const SirTerm *t, uint32_t i) {
    return (t && t->kind == TM_SWITCH && i < t->u.sw.ncase) ? &t->u.sw.cases[i] : NULL;
}
static inline int64_t lv_case_value(const SirCase *c) { return c ? c->value : 0; }
static inline SirBlock lv_case_target(const SirCase *c) { return c ? c->target : SIR_NONE; }
static inline SirBlock lv_term_switch_otherwise(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.otherwise : SIR_NONE;
}
static inline uint8_t lv_term_switch_origin(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.origin_kind : 0;
}
static inline HirId lv_term_switch_cond(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.cond : SIR_NONE;
}
static inline HirId lv_term_switch_cond_whole(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.cond_whole : SIR_NONE;
}
static inline uint32_t lv_term_switch_loop(const SirTerm *t) {
    return (t && t->kind == TM_SWITCH) ? t->u.sw.loop : 0;
}
static inline const SirCallee *lv_term_call_callee(const SirTerm *t) {
    return (t && t->kind == TM_CALL) ? &t->u.call.callee : NULL;
}
static inline uint32_t lv_term_call_nargs(const SirTerm *t) {
    return (t && t->kind == TM_CALL) ? t->u.call.nargs : 0;
}
static inline const SirOperand *lv_term_call_arg(const SirTerm *t, uint32_t i) {
    return (t && t->kind == TM_CALL && i < t->u.call.nargs) ? &t->u.call.args[i] : NULL;
}
static inline const SirPlace *lv_term_call_dest(const SirTerm *t) {
    return (t && t->kind == TM_CALL) ? &t->u.call.dest : NULL;
}
static inline SirBlock lv_term_call_target(const SirTerm *t) {
    return (t && t->kind == TM_CALL) ? t->u.call.target : SIR_NONE;
}
static inline SirBlock lv_term_call_next(const SirTerm *t) { return lv_term_call_target(t); }
static inline uint8_t lv_term_call_kind(const SirTerm *t) {
    const SirCallee *cal = lv_term_call_callee(t);
    return cal ? cal->kind : (uint8_t)0xFF;
}
static inline uint32_t lv_term_call_nact(const SirTerm *t) {
    return (t && t->kind == TM_CALL) ? t->u.call.nact : 0;
}
static inline uint8_t lv_term_trap_kind(const SirTerm *t) {
    return (t && t->kind == TM_TRAP) ? t->u.trap.trap_kind : 0;
}
static inline const SirOperand *lv_term_trap_msg(const SirTerm *t) {
    return (t && t->kind == TM_TRAP) ? &t->u.trap.msg : NULL;
}

/* ---- lv_call_* (the call terminator; SirCall aliases SirTerm) ---- */

static inline const SirCallee *lv_call_callee(const SirCall *c) {
    return lv_term_call_callee(c);
}
static inline uint8_t lv_call_callee_kind(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->kind : (uint8_t)0xFF;
}
static inline uint32_t lv_call_callee_ntargs(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->ntargs : 0;
}
static inline uint8_t lv_call_kind(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->kind : (uint8_t)0xFF;
}
static inline const HirDef *lv_call_def(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->def : NULL;
}
static inline HirId lv_call_decl(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->decl : SIR_NONE;
}
static inline uint16_t lv_call_intrinsic(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->intrinsic : (uint16_t)0;
}
static inline uint32_t lv_call_ntargs(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->ntargs : 0;
}
static inline uint32_t lv_call_ncargs(const SirCall *c) {
    const SirCallee *cal = lv_term_call_callee(c);
    return cal ? cal->ncargs : 0;
}
static inline SirTy lv_call_targ(const SirCall *c, uint32_t i) {
    return lv_callee_targ(lv_term_call_callee(c), i);
}
static inline const struct ConstTerm *lv_call_carg(const SirCall *c, uint32_t i) {
    return lv_callee_carg(lv_term_call_callee(c), i);
}
static inline const SirOperand *lv_call_fnval(const SirCall *c) {
    return lv_callee_fnval(lv_term_call_callee(c));
}
static inline uint32_t lv_call_nargs(const SirCall *c) { return lv_term_call_nargs(c); }
static inline const SirOperand *lv_call_arg(const SirCall *c, uint32_t i) {
    return lv_term_call_arg(c, i);
}
static inline const SirPlace *lv_call_dest(const SirCall *c) {
    return lv_term_call_dest(c);
}
static inline SirBlock lv_call_next(const SirCall *c) {
    return lv_term_call_target(c);
}
static inline uint32_t lv_call_nact(const SirCall *c) { return lv_term_call_nact(c); }
static inline const struct SirSig *lv_call_sig(const SirCall *c) {
    return lv_callee_sig(lv_term_call_callee(c));
}
static inline bool lv_call_is_unsafe(const SirCall *c) {
    return lv_callee_is_unsafe(lv_term_call_callee(c));
}
static inline bool lv_call_diverges(const SirCall *c) {
    return lv_callee_diverges(lv_term_call_callee(c));
}

#endif
