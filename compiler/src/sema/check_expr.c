#include <string.h>
#include "sema/tc.h"
#include "sema/sema.h"
#include "sema/tc_chain.h"

#include "sema/prelude.h"
#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/pat_int.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "syntax/ast.h"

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
static const Type *check_quote(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_empty(Tc *tc, HirExpr *e, const Expect *ex);
static const Type *check_sliceop(Tc *tc, HirExpr *e, const Expect *ex);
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
    { HX_SLICEOP, check_sliceop },
    { HX_BORROW, check_borrow },
    { HX_TRY, check_try },
    { HX_OR, check_or },
    { HX_ORELSE, check_or_else },
    { HX_DEREF, check_deref },
    { HX_BLOCK, check_block_expr },
    { HX_IF, check_if },
    { HX_MATCH, check_match },
    { HX_CTBYTES, check_core },
    { HX_QUOTE, check_quote },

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

/* A quote expression has the category the expected type names when that type
   is a token or one of its refinements; otherwise it is an unrefined
   `token`.  The quote's own template is parsed by the compile-time expander,
   not here. */
static bool quote_result_type(Tc *tc, const Type *t) {
    static const char *const names[] = {
        "token", "expr", "ident", "stmt", "decl", "pattern", "block", NULL
    };
    const char *nm;
    uint32_t i;

    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || !t->decl || !tc || !tc->tctx)
        return false;
    nm = tyctx_sym_str(tc->tctx, ((const HirDef *)(const void *)t->decl)->name);
    if (!nm)
        return false;
    for (i = 0; names[i]; i++)
        if (strcmp(nm, names[i]) == 0)
            return true;
    return false;
}

static const Type *check_quote_token(Tc *tc) {
    if (tc->tctx && tc->sema && tc->names) {
        const HirDef *d = prelude_prim(tc->sema, intern(tc->names, "token", 5));

        if (d)
            return ty_adt(tc->tctx, d, NULL, 0, NULL, 0, NULL, 0);
    }
    return NULL;
}

static const Type *check_quote(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *tok = check_quote_token(tc);
    const Type *want = ex ? ty_prune(ex->ty) : NULL;

    if (want) {
        if (want->kind == TY_ERR || (want->flags & TF_HAS_ERR)) {
            e->ty = want;
            return e->ty;
        }
        if (want->kind == TY_VAR) {
            if (tok && tc->infer)
                (void)tc_unify(tc, want, tok, (InferOrigin){ e->pos, "quote" });
            e->ty = tok ? tok : want;
            return e->ty;
        }
        if (quote_result_type(tc, want)) {
            e->ty = want;
            return e->ty;
        }
        {
            char buf[192];

            ty_str_buf(tc->tctx, want, buf, sizeof buf);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_300,
                          "a quote cannot have non-token type '%s'", buf);
        }
    }
    if (tok) {
        e->ty = tok;
        return e->ty;
    }
    e->ty = tc->tctx ? ty_err(tc->tctx) : NULL;
    return e->ty;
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

/* HX_SLICEOP is the range-index node (AST NK_RANGE_INDEX).  A synthesized
   slice-op that still carries a plain index (NK_INDEX) goes to D06's
   check_index, so a[i] and a[i..j] share one HIR kind when a later stage
   builds it; a real range node is D08's check_range_index. */
static const Type *check_sliceop(Tc *tc, HirExpr *e, const Expect *ex) {
    if (e->ast && e->ast->kind == NK_INDEX)
        return check_index(tc, e, ex);
    return check_range_index(tc, e, ex);
}

static const Type *check_block_expr(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t;
    bool u0;

    if (!e->block)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "block expression has no block");
    /* An `unsafe { ... }` block is typed with the safety context its own
       tokens carry (Q58, §12.2), and the context stops at the closing brace.
       The statement form is HS_UNSAFE, which sets it in check_stmt; a
       statement or tail `unsafe { ... }` arrives here as an HX_BLOCK instead
       (parse_stmt builds NK_EXPR_STMT/NK_UNSAFE, and hir_build_expr lowers
       that to a block), so this is the site that must restore it (ST-M5). */
    u0 = tc->in_unsafe;
    if (e->flags2 & (uint32_t)F2_UNSAFE_BLOCK)
        tc->in_unsafe = true;
    /* The returned type is the block's type; the node itself must carry it too,
       or hir_verify_core aborts on an untyped reachable expression (this bit
       `if` branches and any braced value). */
    t = check_block(tc, e->block, ex);
    tc->in_unsafe = u0;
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

/* ISS-200: the one enforcement point for `F2_NEEDS_UNSAFE`.
   §12.4 forbids an unsafe operation outside an `unsafe` block; the producers
   (pointer arithmetic, the unsafe casts, an ordered pointer comparison, the
   unchecked/volatile builtins, a raw-pointer deref or field access) record
   the operation by setting the flag on the node they type, and this gate is
   the only place that turns the flag into E400.  A gate at each construct was
   ISS-173's mistake: the flag existed and two operations had no gate at all.
   The check runs after the row function returns, so every expression node is
   seen once, with the safety context of the walk that typed it (the context
   is saved and restored around `unsafe` blocks and resets per body).
   typeof's operand is not evaluated (`no_effect`), so it is exempt exactly as
   a `var` global's name is in path_expr.c.  A node whose type is already an
   error has been reported (by the deferred field obligation of strukt.c, or
   by another rule), so it is not reported a second time. */
static bool needs_unsafe_gate(Tc *tc, const HirExpr *e) {
    const Type *t;

    if (!tc || !e || tc->in_unsafe || tc->no_effect)
        return false;
    if (!(e->flags2 & (uint32_t)F2_NEEDS_UNSAFE))
        return false;
    t = e->ty;
    if (t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR)))
        return false;
    return true;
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
    uint32_t hyg0 = tc ? tc->cur_hyg : 0;
    if (!tc || !e)
        return NULL;

    if (e->kind == HX_ERR) {
        if (!e->ty && tc->tctx)
            e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    dyn_omitted_local(tc, e);
    /* Q152: everything checked below is attributed to this node's expansion
       stamp, so tc_err can name the splice chain for a diagnostic raised at any
       depth (unify, coerce, a child node). */
    if (e->hyg != 0)
        tc->cur_hyg = e->hyg;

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
    /* ISS-200: the flag is the operation's record and this is the gate.  The
       error type makes the enclosing expression propagate silently, exactly
       as an inline gate did, so one unsafe operation gives one E400. */
    if (needs_unsafe_gate(tc, e)) {
        e->ty = ty_err(tc->tctx);
        t = tc_err(tc, e->pos, E_400,
                   "this operation requires an `unsafe` block");
    }
    record_use(tc, e, ex);
    tc->cur_hyg = hyg0;
    return t ? t : e->ty;
}
