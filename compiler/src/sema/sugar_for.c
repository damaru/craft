#include "sema/sugar.h"

#include "base/codes.h"
#include "sema/prelude.h"
#include "sema/traits.h"
#include "sema/tc_chain.h"
#include "syntax/ast.h"

/* typeck D12: `for x in e` (language.md §8.5, Q85, Q185).

   The built-in forms are tried first and need no implementation: a range
   (`a..b`, `a..=b`) has one integer bound type and yields that integer; an
   array or slice yields its element, copied when Copy and shared-borrowed
   otherwise (or exclusively borrowed for `^s`); a str yields its u8 byte.

   Any other operand type goes through the level-0 implementation host: when the
   type implements Iterator(I, T) it is the iterator, otherwise it must implement
   IntoIter(C, I) with Iterator(I, T). The two requirements are queried
   with their spec arity (iterated type, item type); before generics installs the
   full tables a missing chain is E505, and the diagnostic says which step is
   missing. Q185's failed-`where` fall-through is a property of the query:
   SAT_NOMATCH and SAT_WHERE_FAILED both continue to IntoIter.

   The binder type is the element type; loop.c then checks the body in the
   scope the builder already created for it. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool int_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t) ||
           (t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT);
}

/* ---- the Q185 query ---- */

static const void *req_of(Tc *tc, bool into) {
    const HirDef *d = NULL;

    if (tc->wk)
        d = into ? tc->wk->req_into_iter : tc->wk->req_iterator;
    if (!d && tc->sema)
        d = wk_get(tc->sema, into ? WK_INTOITER : WK_ITERATOR);
    if (!d || d->kind == DK_NONE)
        return NULL;
    return d;
}

/* Query one protocol with the operand as the first argument and a fresh
   variable for the second; the host reads the item type back through
   out_args. `yield` receives that second concrete argument when matched. */
static SatResult query_one(Tc *tc, const void *req, const Type *arg,
                           const Type *const **out_args, const void **out_sat,
                           const Type **yield) {
    const Type *args[2];
    SatResult r;

    args[0] = arg;
    args[1] = ty_var(tc->tctx, VK_GENERAL, (Pos){ 0 }, false);
    r = tc_sat_query(tc, req, args, 2, out_args, out_sat);
    if (r == SAT_MATCH && yield && out_args && *out_args && (*out_args)[1])
        *yield = ty_prune((*out_args)[1]);
    return r;
}

/* Resolve the whole Q185 chain. `into_yield`, when given, receives the
   iterator type when IntoIter matched but the Iterator(I, T) step did
   not, so the caller can name the broken link. */
static SatResult resolve_iter(Tc *tc, const Type *ty,
                              const Type *const **out_args, const void **out_sat,
                              const Type **into_yield) {
    const void *req;
    const Type *const *o;
    const void *sat;
    const Type *iter = NULL;
    SatResult r;

    if (into_yield)
        *into_yield = NULL;
    if (out_args)
        *out_args = NULL;
    if (out_sat)
        *out_sat = NULL;
    if (!tc || !tc->tctx || !ty)
        return SAT_NOMATCH;
    ty = ty_prune(ty);
    if (!ty)
        return SAT_NOMATCH;
    if (ty->flags & TF_HAS_ERR)
        return SAT_STUCK;               /* error suppression */
    req = req_of(tc, false);
    if (!req)
        return SAT_STUCK;

    o = NULL;
    sat = NULL;
    r = query_one(tc, req, ty, &o, &sat, &iter);
    if (r == SAT_MATCH) {
        if (out_args)
            *out_args = o;
        if (out_sat)
            *out_sat = sat;
        return r;
    }
    if (r == SAT_STUCK)
        return r;

    req = req_of(tc, true);
    if (!req)
        return SAT_NOMATCH;
    o = NULL;
    sat = NULL;
    r = query_one(tc, req, ty, &o, &sat, &iter);
    if (r != SAT_MATCH)
        return r;
    if (!iter)
        return SAT_NOMATCH;

    req = req_of(tc, false);
    if (!req)
        return SAT_NOMATCH;
    o = NULL;
    sat = NULL;
    r = query_one(tc, req, iter, &o, &sat, NULL);
    if (r == SAT_MATCH) {
        if (out_args)
            *out_args = o;
        if (out_sat)
            *out_sat = sat;
        return r;
    }
    if (into_yield && r != SAT_STUCK)
        *into_yield = iter;
    return r;
}

SatResult for_iter_query(Tc *tc, const Type *ty, const Type *const **out_args,
                         const void **out_sat) {
    return resolve_iter(tc, ty, out_args, out_sat, NULL);
}

/* ---- built-in forms ---- */

/* A range's two bounds have one integer type, defaulted to i32 for literals.
   The node itself carries that type so the HIR verifier sees it typed. */
static const Type *range_elem(Tc *tc, HirExpr *r) {
    const Type *lo, *hi, *t;

    if (!r->a || !r->b) {
        r->ty = ty_err(tc->tctx);
        return tc_err(tc, r->pos, E_399, "range without both bounds");
    }
    lo = check_expr(tc, r->a, NULL);
    hi = check_expr(tc, r->b, NULL);
    if (!lo || !hi || has_err(lo) || has_err(hi)) {
        r->ty = ty_err(tc->tctx);
        return r->ty;
    }
    if (tc->infer) {
        if (!tc_unify(tc, lo, hi,
                      (InferOrigin){ r->pos, "range bounds" })) {
            r->ty = ty_err(tc->tctx);
            return r->ty;
        }
    } else if (ty_prune(lo)->shape != ty_prune(hi)->shape) {
        r->ty = ty_err(tc->tctx);
        return tc_err(tc, r->pos, E_300,
                      "range bounds have different types");
    }
    t = ty_prune(lo);
    if (t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT)
        t = ty_prim(tc->tctx, P_I32);
    if (!int_like(t)) {
        char ts[192];

        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        r->ty = ty_err(tc->tctx);
        return tc_err(tc, r->pos, E_300,
                      "range bounds must have an integer type, not '%s'", ts);
    }
    r->ty = t;
    return t;
}

static const Type *not_iterable(Tc *tc, HirStmt *st, const Type *it) {
    char ts[192];

    ty_str_buf(tc->tctx, it, ts, sizeof ts);
    return tc_err(tc, st->e->pos, E_505,
                  "type '%s' is not iterable: no implementation of Iterator or "
                  "IntoIter (Q185 chain unavailable at M3)", ts);
}

static const Type *chain_broken(Tc *tc, HirStmt *st, const Type *it,
                                const Type *iter) {
    char cs[192], is[192];

    ty_str_buf(tc->tctx, it, cs, sizeof cs);
    ty_str_buf(tc->tctx, iter, is, sizeof is);
    return tc_err(tc, st->e->pos, E_505,
                  "type '%s' implements IntoIter yielding '%s', but '%s' "
                  "is not an Iterator (Q185 chain unavailable at M3)",
                  cs, is, is);
}

static const Type *user_elem(Tc *tc, HirStmt *st, const Type *it) {
    const Type *const *outs = NULL;
    const void *sat = NULL;
    const Type *iter = NULL;
    SatResult r = resolve_iter(tc, it, &outs, &sat, &iter);

    if (r == SAT_STUCK) {
        /* An integer literal is already an integer, so it can never be
           iterable; a general variable may still resolve to an iterator. A
           hole inside a constructor (`Option(_)`) is not a bare variable: the
           range head is known and no implementation of Iterator or IntoIter has
           it, so the loop reports E505 rather than typing its body with an
           error type. */
        if (it->kind == TY_VAR && it->var && it->var->vk == VK_INT)
            return not_iterable(tc, st, ty_prim(tc->tctx, P_I32));
        if (it->kind != TY_VAR)
            return not_iterable(tc, st, it);
        return ty_err(tc->tctx);
    }
    if (r == SAT_MATCH && outs && outs[1])
        return ty_prune(outs[1]);
    if (iter)
        return chain_broken(tc, st, it, iter);
    return not_iterable(tc, st, it);
}

static const Type *iter_elem(Tc *tc, HirStmt *st, const Type *it) {
    const Type *base, *elem, *routed;
    bool excl = false;

    if (!it) {
        st->e->ty = ty_err(tc->tctx);
        return st->e->ty;
    }
    it = ty_prune(it);
    if (has_err(it))
        return ty_err(tc->tctx);

    /* A type parameter, or a borrow/slice of one, is the generics stage's to resolve. */
    if (it->kind == TY_PARAM || it->kind == TY_REF || it->kind == TY_MUT ||
        it->kind == TY_SLICE || it->kind == TY_SLICE_MUT) {
        routed = tc_param_route(tc, st->e, PU_FOR, it);
        if (routed)
            return routed;
    }

    base = it;
    if (base->kind == TY_REF || base->kind == TY_MUT) {
        excl = base->kind == TY_MUT;
        base = ty_prune(base->elem);
    }
    if (base && (base->kind == TY_ARRAY || base->kind == TY_SLICE ||
                 base->kind == TY_SLICE_MUT)) {
        elem = base->elem;
        if (!elem)
            return ty_err(tc->tctx);
        if (excl)
            return ty_mut(tc->tctx, region_elided(tc->tctx), elem);
        return ty_is_copy(tc->tctx, elem)
                   ? elem
                   : ty_ref(tc->tctx, region_elided(tc->tctx), elem);
    }
    if (base && base->kind == TY_STR)
        return ty_prim(tc->tctx, P_U8);

    return user_elem(tc, st, it);
}

const Type *check_for_iter(Tc *tc, HirStmt *st, const Expect *ex) {
    const Type *elem;

    (void)ex;
    if (!tc || !st)
        return NULL;
    if (!st->e) {
        elem = tc_err(tc, st->pos, E_399, "for without an iterable");
    } else if (st->e->ast && st->e->ast->kind == NK_RANGE) {
        elem = range_elem(tc, st->e);
    } else {
        elem = iter_elem(tc, st, check_expr(tc, st->e, NULL));
    }
    if (!elem)
        elem = ty_err(tc->tctx);
    if (st->def)
        st->def->ty = elem;
    return elem;
}
