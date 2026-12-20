#include "sema/tc.h"
#include "sema/tc_chain.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"

/* M3b B19: tuples, tuple fields (E307) and array literals (Q164, Q44), plus
   the builtin `.len`.  An array literal takes its element type and length from
   the expected type or, without one, from its elements; a trailing `..` needs
   an expected length and a Zeroable element type (E301) and fills the rest
   with zeros.  `.len` is `usize` for arrays, slices and str. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *want_of(const Expect *ex) {
    return ex && ex->ty ? ty_prune(ex->ty) : NULL;
}

const Type *check_tuple(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *want, *res;
    const Type *const *hints = NULL;
    const Type **kids;
    uint32_t n, i;

    if (!tc || !e)
        return NULL;
    n = e->list.n;
    if (n == 0) {
        /* Q205 unit handling: `()` is the empty value, type `void` (its type
           position already elaborates to void, the empty result type). */
        const Type *w = want_of(ex);

        if (w && w->kind != TY_ERR && w->kind != TY_VAR &&
            !(w->kind == TY_PRIM && w->prim == P_VOID)) {
            char ts[192];

            ty_str_buf(tc->tctx, w, ts, sizeof ts);
            return e->ty = tc_err(tc, e->pos, E_300,
                                  "unit value '()' does not match expected type '%s'",
                                  ts);
        }
        return e->ty = ty_prim(tc->tctx, P_VOID);
    }
    if (n == 1)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "tuple literal with %u elements", n);

    want = want_of(ex);
    if (want) {
        if (want->kind == TY_ERR || has_err(want))
            return e->ty = ty_err(tc->tctx);
        if (want->kind == TY_TUPLE) {
            if (want->n != n) {
                char ts[192];

                ty_str_buf(tc->tctx, want, ts, sizeof ts);
                return e->ty = tc_err(tc, e->pos, E_300,
                                      "tuple literal has %u elements, expected '%s'",
                                      n, ts);
            }
            hints = want->kids;
        } else if (want->kind != TY_VAR) {
            char ts[192];

            ty_str_buf(tc->tctx, want, ts, sizeof ts);
            return e->ty = tc_err(tc, e->pos, E_300,
                                  "tuple literal does not match expected type '%s'",
                                  ts);
        }
    }

    kids = arena_alloc(tyctx_arena(tc->tctx), n * sizeof *kids);
    for (i = 0; i < n; i++) {
        HirExpr *el = e->list.v[i];
        const Type *hint = hints ? hints[i] : NULL;
        const Type *et;

        if (!el)
            return e->ty = tc_err(tc, e->pos, E_399,
                                  "tuple element %u has no expression", i);
        if (hint) {
            Expect ee = { hint, CX_VALUE };

            et = check_expr(tc, el, &ee);
        } else {
            et = check_expr(tc, el, NULL);
        }
        if (!et)
            return e->ty = tc_err(tc, el->pos, E_399,
                                  "tuple element %u has no type", i);
        if (has_err(et))
            return e->ty = ty_err(tc->tctx);
        if (hint) {
            et = tc_coerce(tc, el, hint);
            if (!et || has_err(et))
                return e->ty = ty_err(tc->tctx);
        }
        kids[i] = et;
    }

    res = ty_tuple(tc->tctx, kids, n);
    if (want) {
        if (want->kind == TY_TUPLE) {
            if (tc->infer &&
                !tc_unify(tc, res, want,
                          (InferOrigin){ e->pos, "tuple literal" }))
                return e->ty = ty_err(tc->tctx);
            res = want;
        } else if (tc->infer &&
                   !tc_unify(tc, res, want,
                             (InferOrigin){ e->pos, "tuple literal" })) {
            return e->ty = ty_err(tc->tctx);
        } else {
            res = ty_prune(want);
        }
    }
    return e->ty = res;
}

/* A trailing `..` zero-fills the rest; the remaining length is the expected
   array length minus the written elements (Q164, Q44). */
static const Type *zero_fill(Tc *tc, HirExpr *e, const Type *want,
                             const Type *elem, uint32_t written) {
    const ConstTerm *rem;
    unsigned aerr = 0;

    rem = cterm_arith(tc->tctx, CTO_SUB, want->len,
                      cterm_val(tc->tctx, (uint64_t)written), &aerr);
    if (aerr || !rem) {
        char ts[192];

        ty_str_buf(tc->tctx, want, ts, sizeof ts);
        return e->ty = tc_err(tc, e->pos, E_300,
                              "array literal has %u elements, too many for '%s'",
                              written, ts);
    }
    if (!tc_require_zeroable(tc, elem, e->pos, "array element"))
        return e->ty = ty_err(tc->tctx);
    return e->ty = want;
}

const Type *check_array(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *want, *elem = NULL, *res;
    bool zfill, bad = false;
    uint32_t n, i;

    if (!tc || !e)
        return NULL;
    n = e->list.n;
    zfill = e->ast && (e->ast->flags & NF_ZERO_FILL);
    want = want_of(ex);

    if (want) {
        if (want->kind == TY_ERR || has_err(want))
            return e->ty = ty_err(tc->tctx);
        if (want->kind == TY_ARRAY) {
            if (!want->len)
                return e->ty = tc_err(tc, e->pos, E_399,
                                      "array type without a length");
            elem = want->elem;
            if (!elem || elem->kind == TY_ERR || has_err(elem))
                return e->ty = ty_err(tc->tctx);
        } else if (want->kind != TY_VAR) {
            char ts[192];

            ty_str_buf(tc->tctx, want, ts, sizeof ts);
            return e->ty = tc_err(tc, e->pos, E_300,
                                  "array literal cannot initialize type '%s'", ts);
        }
    }

    if (zfill && !(want && want->kind == TY_ARRAY)) {
        if (!want || want->kind == TY_VAR)
            return e->ty = tc_err(tc, e->pos, E_311,
                                  "the length of '..' must come from an expected "
                                  "array type; add a type annotation");
    }
    if (n == 0 && !want)
        return e->ty = tc_err(tc, e->pos, E_311,
                              "cannot infer the type of an empty array literal; "
                              "add a type annotation");

    for (i = 0; i < n; i++) {
        HirExpr *el = e->list.v[i];
        const Type *et;

        if (!el) {
            bad = true;
            continue;
        }
        if (elem && elem->kind != TY_ERR && !has_err(elem)) {
            Expect ee = { elem, CX_VALUE };

            et = check_expr(tc, el, &ee);
        } else {
            et = check_expr(tc, el, NULL);
        }
        if (!et || has_err(et)) {
            bad = true;
            continue;
        }
        if (elem) {
            et = tc_coerce(tc, el, elem);
            if (!et || has_err(et))
                bad = true;
        } else if (i == 0) {
            elem = et;
        } else {
            et = tc_coerce(tc, el, elem);
            if (!et || has_err(et))
                bad = true;
        }
    }
    if (bad)
        return e->ty = ty_err(tc->tctx);

    if (!elem) {
        if (want && want->kind == TY_ARRAY)
            elem = want->elem;
        else
            return e->ty = tc_err(tc, e->pos, E_311,
                                  "cannot infer the element type of the array "
                                  "literal; add a type annotation");
    }
    if (ty_prune(elem) && ty_prune(elem)->kind == TY_PRIM &&
        ty_prune(elem)->prim == P_VOID)
        return e->ty = tc_err(tc, e->pos, E_319,
                              "an array element cannot have type 'void'");

    if (want && want->kind == TY_ARRAY) {
        if (zfill)
            return zero_fill(tc, e, want, elem, n);
        if (want->len->k != CONST_VAL || want->len->val != n) {
            char ts[192];

            ty_str_buf(tc->tctx, want, ts, sizeof ts);
            return e->ty = tc_err(tc, e->pos, E_300,
                                  "array literal has %u elements, expected '%s'",
                                  n, ts);
        }
        return e->ty = want;
    }

    res = ty_array(tc->tctx, elem, cterm_val(tc->tctx, (uint64_t)n));
    if (want && want->kind == TY_VAR && tc->infer &&
        !tc_unify(tc, res, want,
                  (InferOrigin){ e->pos, "array literal" }))
        return e->ty = ty_err(tc->tctx);
    return e->ty = res;
}
