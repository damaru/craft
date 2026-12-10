#include "sema/tc.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/pat_int.h"
#include "sema/sugar.h"
#include "sema/traits.h"

/* M3b B11: the expression dispatcher.  M3b's own construct kinds are rows of
   the table below; the remaining M3c/M3d construct kinds are left to the
   tc_rows_c[]/tc_rows_d[] tables, whose unfilled default is E399.  Kinds at
   or above HK_EXT_BASE and HX_OTHER nodes go to the registries in typer.h. */

typedef struct ExprRow {
    uint32_t kind;
    CheckExprFn fn;
} ExprRow;

static const Type *check_core(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_block_expr(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_empty(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_slice_pending(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_try_pending(Tc *tc, HirExpr *e, const Expect *ex);
static const ExprRow expr_rows[] = {
    { HX_INT, check_lit },
    { HX_FLOAT, check_lit },
    { HX_STR, check_lit },
    { HX_CHAR, check_lit },
    { HX_BOOL, check_lit },
    { HX_NULL, check_lit },
    { HX_DURATION, check_lit },

    { HX_LOCAL, check_path },
    { HX_DEF, check_path },
    { HX_QUAL, check_path },
    { HX_TYPE, check_path },

    { HX_MEMBER, check_field },
    { HX_UNARY, check_unary },
    { HX_BINARY, check_binary },
    { HX_CAST, check_cast },
    { HX_CALL, check_call },
    { HX_ARRAY, check_array },
    { HX_STRUCTLIT, check_structlit },
    { HX_TUPLE, check_tuple },
    { HX_INDEX, check_index },
    { HX_SLICEOP, check_slice_pending },
    { HX_BORROW, check_borrow },
    { HX_TRY, check_try_pending },
    { HX_DEREF, check_deref },
    { HX_BLOCK, check_block_expr },
    { HX_IF, check_if },
    { HX_MATCH, check_match },

    { HK_COERCE, check_core },
    { HK_REQCALL, check_core },
    { HK_BORROW_CORE, check_core },
    { HK_DEREF_BI, check_core },
    { HK_INDEX_BI, check_core },
    { HK_VIEW, check_core },
    { HK_TEMP, check_core },
    { HK_FIELD_TUPLE, check_core },
    { HK_VARIANT, check_core },
    { HK_CLOSURE_CORE, check_core },

    { 0, NULL }
};

static const ExprRow *row_find(uint32_t kind) {
    for (const ExprRow *r = expr_rows; r->fn; r++)
        if (r->kind == kind)
            return r;
    return NULL;
}

/* Core nodes are produced by the checkers of their construct and already
   carry the type; a later re-check only reads it back. */
static const Type *check_core(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    if (e->ty)
        return e->ty;
    return tc_err(tc, e->pos, E_399, "core expression kind %u has no type",
                  (unsigned)e->kind);
}

static const Type *check_empty(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    return tc_err(tc, e->pos, E_399, "expression kind %u is not implemented yet",
                  (unsigned)e->kind);
}

/* Rule 1 of dyn.md §3: in a dynamic unit an omitted local annotation has type
   Dyn.  An annotated local is typed by its own checker. */
static void dyn_omitted_local(Tc *tc, HirExpr *e) {
    HirDef *d = e->def;

    if (!d || d->ty || d->kind != DK_LOCAL || d->as.local.ty)
        return;
    if (tc->dyn && tc->dyn->omitted)
        d->ty = tc->dyn->omitted(tc->dyn->self, tc, d);
}

/* Range indexing is D08's row; until it lands, type the operands and report
   the gap, so the tree stays typed and the verifier has nothing to abort on.
   Plain `x[k]` is D06's check_index, declared in sugar.h. */
static const Type *check_slice_pending(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    if (e->a)
        (void)check_expr(tc, e->a, NULL);
    if (e->b)
        (void)check_expr(tc, e->b, NULL);
    if (e->c)
        (void)check_expr(tc, e->c, NULL);
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_399,
                  "index expressions are not implemented yet (M3d)");
}

/* `?` is typed by the error-propagation stage (M3c). The one case M3 decides
   now is a `?` inside a defer body: scan_expr reports E300 and marks the node
   with TY_ERR, so this row must not report a second, unrelated error. */
static const Type *check_try_pending(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    if (e->a)
        (void)check_expr(tc, e->a, NULL);
    if (e->b)
        (void)check_expr(tc, e->b, NULL);
    if (e->ty)
        return e->ty;
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_399, "'?' is not implemented yet (M3c)");
}

static const Type *check_block_expr(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t;

    if (!e->block)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "block expression has no block");
    /* The returned type is the block's type; the node itself must carry it too,
       or hir_verify_core aborts on an untyped reachable expression (this bit
       `if` branches and any braced value). */
    t = check_block(tc, e->block, ex);
    if (t)
        e->ty = t;
    return e->ty;
}

static bool is_place_read(const HirExpr *e) {
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_MEMBER:
        return !e->def || e->def->kind != DK_METHOD;
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def && e->def->kind == DK_VAR;
    default:
        return false;
    }
}

/* D7: a by-value place read carries the use mode M5 observes.  A type that is
   still an unbound variable cannot decide Copy; it is filled in by a later
   read of the same node after inference. */
static void record_use(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t;

    if (tc->no_effect || !e->ty || !is_place_read(e))
        return;
    if (ex && ex->cx != CX_VALUE)
        return;
    t = ty_prune(e->ty);
    if (!t || t->kind == TY_ERR || t->kind == TY_VAR)
        return;
    e->flags2 = (e->flags2 & ~(uint32_t)F2_USE_MASK) |
                (ty_is_copy(tc->tctx, t) ? (uint32_t)F2_USE_COPY
                                         : (uint32_t)F2_USE_MOVE);
}

const Type *check_expr(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t = NULL;

    if (!tc || !e)
        return NULL;

    if (e->kind == HX_ERR) {
        if (!e->ty && tc->tctx)
            e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    dyn_omitted_local(tc, e);

    if (e->kind >= HK_EXT_BASE) {
        ExtCheck fn = tc_ext_find(e->kind);

        if (!fn) {
            e->ty = tc->tctx ? ty_err(tc->tctx) : NULL;
            return tc_err(tc, e->pos, E_399,
                          "extension expression kind %u is not registered",
                          (unsigned)e->kind);
        }
        t = fn(tc, e, ex);
    } else if (e->kind == HX_OTHER) {
        ExtCheck fn = tc_other_find(e->other);

        if (!fn) {
            e->ty = tc->tctx ? ty_err(tc->tctx) : NULL;
            return tc_err(tc, e->pos, E_399,
                          "AST form %u is not registered for HX_OTHER",
                          (unsigned)e->other);
        }
        t = fn(tc, e, ex);
    } else {
        const ExprRow *r = row_find(e->kind);

        if (r) {
            t = r->fn(tc, e, ex);
        } else {
            const TcRow *row = tc_row_expr(tc, e->kind);

            t = row->fn.expr(tc, e, ex);
        }
    }

    if (!t)
        t = e->ty ? e->ty : check_empty(tc, e, ex);
    /* Invariant: a checked expression always carries a type.  A checker that
       only returned a type (or returned NULL after reporting) would otherwise
       leave the node untyped, and hir_verify_core turns that into an abort
       rather than a diagnostic (HX_BLOCK and HX_INDEX did exactly that). */
    if (!e->ty)
        e->ty = t ? t : (tc->tctx ? ty_err(tc->tctx) : NULL);
    record_use(tc, e, ex);
    return t ? t : e->ty;
}
