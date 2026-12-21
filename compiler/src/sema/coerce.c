#include <string.h>

#include "sema/tc.h"
#include "dyn/dyn.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "dyn_check.h"
#include "sema/hir_core.h"

/* M3b B12: expected-type coercions.  The four conversions of the closed
   CoKind list are the only ones the language allows without `as`; everything
   else is ordinary unification, which ignores regions (Requirement 4) and so
   covers `str(static)` for `str(a)` and lifetime differences on borrows.

   The rewrite is in place (D1): the caller keeps its HirExpr* and this file
   moves the original node into the coercion's operand, then overwrites the
   original with the HK_COERCE node from the builder. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool is_excl_view(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_MUT || t->kind == TY_SLICE_MUT)
        return true;
    return t->kind == TY_DYN && (t->aux & 3) == DYN_MUT;
}

/* Direct call arguments and receivers are the only reborrow sites (Q77); a
   value with no place behind it is moved, not reborrowed. */
static bool is_place(const HirExpr *e) {
    switch (e->kind) {
    case HX_LOCAL:
    case HX_QUAL:
    case HX_DEF:
    case HX_MEMBER:
    case HX_INDEX:
    case HX_DEREF:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
    case HK_DEREF_BI:
    case HK_FIELD_TUPLE:
        return true;
    default:
        return false;
    }
}

static bool is_fn_literal(const HirExpr *e) {
    if (e->kind == HX_CLOSURE)
        return e->ncaps == 0;
    if (e->kind == HK_CLOSURE_CORE) {
        const HirCore *c = hir_core(e);

        return c && c->u.closure.ncaps == 0;
    }
    return false;
}

/* ptr(T) -> ptr(const(T)): same pointee up to regions. */
/* A function type, or a borrow of one: the shapes an expected closure can
   arrive as. */
static bool is_fn_type(const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind == TY_ERR)
        return false;
    if (t->kind == TY_FN)
        return true;
    if (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN ||
        t->kind == TY_GC)
        return ty_prune(t->elem)->kind == TY_FN;
    return false;
}

static bool is_add_const(const Type *have, const Type *want) {
    have = ty_prune(have);
    want = ty_prune(want);
    if (!have || !want || have->kind != TY_PTR || want->kind != TY_PTR)
        return false;
    if (!want->elem || want->elem->kind != TY_CONST)
        return false;
    return have->elem && have->elem->shape == want->elem->elem->shape;
}

/* The C `char *` side of the FFI boundary, with or without `const`. */
static bool is_c_char_ptr(const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind != TY_PTR)
        return false;
    t = ty_prune(t->elem);
    if (t && t->kind == TY_CONST)
        t = ty_prune(t->elem);
    return t && t->kind == TY_PRIM && t->prim == P_C_CHAR;
}

/* n24: `ptr (const) c_char -> str` is allowed only for the result of a call to
   a foreign declaration (the reverse of the emitted sc_cstr argument
   conversion, which the emitter performs on argument position).  The wrap
   records the *call's* source position, so the asymmetry is visible in the
   typed HIR when a reviewer asks why a C pointer became a str without `as`. */
static bool is_foreign_c_char_call(const HirExpr *e) {
    const HirDef *d;

    if (!e || e->kind != HX_CALL)
        return false;
    d = e->def ? e->def : (e->a ? e->a->def : NULL);
    if (!d || (d->kind != DK_FOREIGN_FN && (d->flags & DF_FOREIGN) == 0 &&
               !(d->kind == DK_FN && d->as.fn.body == NULL &&
                 (d->flags & DF_UNSAFE) != 0)))
        return false;
    return is_c_char_ptr(e->ty);
}

static bool is_reborrow(const HirExpr *e, const Type *have, const Type *want) {
    have = ty_prune(have);
    want = ty_prune(want);
    if (!have || !want || have->kind != want->kind || !is_excl_view(have))
        return false;
    if (have->kind == TY_DYN && have->decl != want->decl)
        return false;
    return have->shape == want->shape && is_place(e);
}

static const Type *wrap(Tc *tc, HirExpr *e, CoKind kind, const Type *want) {
    HirExpr *operand = hexpr_new(tc->sema, (HirExprKind)e->kind, e->pos);
    HirExpr *node;

    if (!operand)
        return tc_err(tc, e->pos, E_399, "coercion operand could not be built");
    *operand = *e;
    node = hir_mk_coerce(tc->sema, e->pos, kind, operand);
    if (!node)
        return tc_err(tc, e->pos, E_399, "coercion node could not be built");
    *e = *node;
    e->ty = want;
    return want;
}

/* M10's dynamic hook may replace the node pointer itself; copy a replacement
   back into the caller's node so the in-place contract still holds. */
static bool dyn_hook_coerce(Tc *tc, HirExpr *e, const Type *have, const Type *want,
                            const Type **out) {
    HirExpr *cur = e;

    if (!tc->dyn || !tc->dyn->coerce)
        return false;
    if (!tc->dyn->coerce(tc->dyn->self, tc, &cur, have, want))
        return false;
    if (cur && cur != e)
        *e = *cur;
    *out = (cur && cur->ty) ? cur->ty : want;
    return true;
}

static const Type *coerce_impl(Tc *tc, HirExpr *e, const Type *want) {
    const Type *have;
    const Type *out;

    if (!tc || !e)
        return NULL;
    if (!want) {
        if (!e->ty)
            (void)check_expr(tc, e, NULL);
        return e->ty;
    }

    /* A closure literal must be typed against the expected type, not in
       isolation: the expected `(A) -> R` supplies its parameter and result
       types, and it is also what makes E016 reachable (a capturing literal
       assigned to a plain function pointer).  Typing it with no expectation
       and coercing afterwards accepted such literals in argument position
       while the same literal in a declaration was rejected. */
    if (!e->ty && e->kind == HX_CLOSURE && is_fn_type(want)) {
        Expect ex;
        memset(&ex, 0, sizeof ex);
        ex.ty = want;
        (void)check_expr(tc, e, &ex);
    }

    /* `null` before it is typed: the expected type is the only thing that can
       give it the pointed-to type, so hand it to check_expr instead of
       wrapping an untyped node.  ISS-172: the old early wrap built a CO_NULL
       whose operand was the HX_NULL still without a type, and hir_verify_core
       aborts on a reachable expression with no type (a bare `null` argument
       was an internal error).  A `null` with no expected type still reaches
       lit_null without one and is E311 there. */
    if (!e->ty && e->kind == HX_NULL && !has_err(want)) {
        Expect ex;
        memset(&ex, 0, sizeof ex);
        ex.ty = want;
        ex.cx = CX_VALUE;
        (void)check_expr(tc, e, &ex);
    }

    if (!e->ty)
        (void)check_expr(tc, e, NULL);
    if (want && tc_expr_diverges(tc, e)) {
        /* ISS-191: §8.2 makes a diverging call unify with every type, and no
           coercion node is built because there is nothing to convert.  The
           call's own result type is void, so the emitter could not tell which
           type this position needs; stamping the expected type is what wrap()
           already does for every coerced node, and it is the only record of
           the value the position is for.  Nothing reads the call's result. */
        e->ty = want;
        return want;
    }
    have = e->ty;
    if (!have)
        return NULL;

    if (dyn_hook_coerce(tc, e, have, want, &out))
        return out;

    if (has_err(have) || has_err(want))
        return have;

    /* M4d MD-2: a borrow or owned value to a trait-object target
       (spec/generics.md §5): `&x` -> dyn_ref, `^x` -> dyn_mut and an owned
       value -> dyn_own.  A receiver that is already a trait object takes the
       ordinary shape/unify path below. */
    if (ty_prune(want)->kind == TY_DYN && ty_prune(have)->kind != TY_DYN) {
        unsigned rc = tc_dyn_coerce_into(tc, e, have, want);

        if (rc != 0)
            return e->ty ? e->ty : ty_err(tc->tctx);
        return wrap(tc, e, CO_DYN, want);
    }

    if (e->kind == HX_NULL && ty_prune(want)->kind == TY_PTR)
        return wrap(tc, e, CO_NULL, want);

    /* A null pointer constant (`null`, `null as ptr T`, or `0`) is accepted
       where a function pointer is expected (C99 6.3.2.3p3). */
    if (ty_prune(want)->kind == TY_FN &&
        (e->kind == HX_NULL ||
         (e->kind == HX_CAST && e->a && e->a->kind == HX_NULL)))
        return wrap(tc, e, CO_NULL, want);

    if (is_fn_literal(e) && ty_prune(want)->kind == TY_FN &&
        ty_prune(have)->kind != TY_FN)
        return wrap(tc, e, CO_FN_LIT, want);

    if (ty_prune(want)->kind == TY_PTR && e->kind == HX_INT &&
        e->lit.u.i.mag == 0 && !e->lit.u.i.overflow)
        return wrap(tc, e, CO_NULL, want);

    if (is_add_const(have, want))
        return wrap(tc, e, CO_ADD_CONST, want);

    if (is_reborrow(e, have, want))
        return wrap(tc, e, CO_REBORROW, want);

    if (ty_prune(want)->kind == TY_STR && is_foreign_c_char_call(e))
        return wrap(tc, e, CO_STR_FROM_C, want);

    if (!tc->infer) {
        char as[192], bs[192];

        if (ty_prune(have)->shape == ty_prune(want)->shape)
            return have;
        ty_str_buf(tc->tctx, ty_prune(have), as, sizeof as);
        ty_str_buf(tc->tctx, ty_prune(want), bs, sizeof bs);
        return tc_err(tc, e->pos, E_300, "type mismatch: cannot unify '%s' with '%s'",
                      as, bs);
    }

    if (!tc_unify(tc, have, want, (InferOrigin){ e->pos, "coercion" })) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    return ty_prune(want);
}

/* Q152: coercion is where a spliced expression's type mismatch is reported, and
   check_expr has already restored the ambient stamp by the time we unify.  Wrap
   the body so a diagnostic raised inside names the splice chain. */
const Type *tc_coerce(Tc *tc, HirExpr *e, const Type *want) {
    const Type *out;
    uint32_t hyg0 = tc ? tc->cur_hyg : 0;

    if (tc && e && e->hyg != 0)
        tc->cur_hyg = e->hyg;
    out = coerce_impl(tc, e, want);
    if (tc)
        tc->cur_hyg = hyg0;
    return out;
}
