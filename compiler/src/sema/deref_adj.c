#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/sugar.h"

#include "syntax/ast.h"

/* M3d D03: `&g`, `^g` and `*g` through the user `Deref`/`DerefMut`
   requirements (language.md §7.2, Q155).

   `&g`/`^g` are the calls `Deref.deref(&g)` and `DerefMut.deref_mut(^g)`:
   the argument is the built-in borrow of the place with the `BO_DEREF_CALL`
   origin, and the result is `ref(_, U)` or `mut(_, U)`.  `*g` is the built-in
   deref of that call, which is the place of type `U` the spec describes.  The
   requirement and the target `U` come from the `SatHost.query` seam when one
   is installed; the requirement definition falls back to the prelude's
   `Deref`/`DerefMut` declarations when the `WellKnown` table is not filled. */

static const Region *elided(Tc *tc) {
    return region_elided(tc->tctx);
}

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const void *req_of(Tc *tc, bool mut) {
    const void *req = NULL;

    if (tc->wk)
        req = mut ? tc->wk->req_deref_mut : tc->wk->req_deref;
    if (!req && tc->sema)
        req = wk_get(tc->sema, mut ? WK_DEREFMUT : WK_DEREF);
    return req;
}

static Sym op_of(Tc *tc, bool mut) {
    const char *s = mut ? "deref_mut" : "deref";

    return intern(tc->names, s, strlen(s));
}

/* The `U` of `Deref(T, U)`/`DerefMut(T, U)`: bind the second argument through
   the host query.  A missing host or a non-match returns NULL; borrow.c only
   reaches here after its own matching query. */
static const Type *target_of(Tc *tc, const void *req, const Type *t, Pos at) {
    const Type *args[2];
    const Type *const *out = NULL;
    const void *sat = NULL;

    if (!req || !t || !tc->sat || !tc->sat->query)
        return NULL;
    args[0] = t;
    args[1] = ty_var(tc->tctx, VK_GENERAL, at, false);
    if (tc->sat->query(tc->sat->self, tc->tctx, req, args, 2, &out, &sat) !=
        SAT_MATCH)
        return NULL;
    if (!out || !out[1])
        return NULL;
    return ty_prune(out[1]);
}

/* An already-resolved type argument: HT_NAME carries the elaborated Type in
   `.ty`, which hir_zonk rewrites in place like every other HirTy. */
static HirTy *tyarg_of(Tc *tc, const Type *t, Pos at) {
    HirTy *h = hty_new(tc->sema, HT_NAME, at);

    h->ty = t;
    return h;
}

static HirTys tyargs_of(Tc *tc, const Type *t, const Type *u, Pos at) {
    HirTys ts;

    ts.v = arena_alloc(tc->sema->arena, 2 * sizeof *ts.v);
    ts.v[0] = tyarg_of(tc, t, at);
    ts.v[1] = tyarg_of(tc, u, at);
    ts.n = 2;
    return ts;
}

/* The requirement call itself: `deref(&place)` / `deref_mut(^place)`. */
static HirExpr *mk_call(Tc *tc, HirExpr *place, bool excl, Pos at) {
    const Type *t, *u;
    const void *req;
    HirExpr *recv, *call;
    HirExprs args;
    HirTys tyargs;

    if (!tc || !place)
        return NULL;
    t = place->ty ? ty_prune(place->ty) : NULL;
    if (!t) {
        t = check_expr(tc, place, NULL);
        if (!t)
            return NULL;
        t = ty_prune(t);
    }
    if (has_err(t))
        return NULL;
    req = req_of(tc, excl);
    u = target_of(tc, req, t, at);
    if (!u)
        return NULL;

    recv = hir_mk_borrow(tc->sema, at, excl, place,
                         place->kind == HK_TEMP, BO_DEREF_CALL);
    recv->ty = excl ? ty_mut(tc->tctx, elided(tc), t)
                    : ty_ref(tc->tctx, elided(tc), t);

    args.v = arena_alloc(tc->sema->arena, sizeof *args.v);
    args.v[0] = recv;
    args.n = 1;
    tyargs = tyargs_of(tc, t, u, at);

    call = hir_mk_reqcall(tc->sema, at, req, op_of(tc, excl), tyargs, args, 0);
    call->ty = excl ? ty_mut(tc->tctx, elided(tc), u)
                    : ty_ref(tc->tctx, elided(tc), u);
    return call;
}

/* No hir_mk_deref_bi builder exists in hir_core.h; build the node directly as
   match.c and pat_dpat.c do. */
static HirExpr *mk_place(Tc *tc, HirExpr *ref, Pos at) {
    const Type *rt = ref ? ty_prune(ref->ty) : NULL;
    HirExpr *e;
    HirCore *c;

    if (!rt || has_err(rt) || !rt->elem)
        return NULL;
    e = hexpr_new(tc->sema, (HirExprKind)HK_DEREF_BI, at);
    c = arena_alloc(tc->sema->arena, sizeof *c);
    memset(c, 0, sizeof *c);
    c->kind = HK_DEREF_BI;
    c->u.deref.kind = (TyKind)rt->kind;
    e->a = ref;
    e->ty = rt->elem;
    e->ext = c;
    return e;
}

static HirExpr *place_call(Tc *tc, HirExpr *place, bool excl, Pos at) {
    HirExpr *call = mk_call(tc, place, excl, at);

    return call ? mk_place(tc, call, at) : NULL;
}

HirExpr *deref_borrow_call(Tc *tc, HirExpr *place, bool excl, Pos at) {
    return mk_call(tc, place, excl, at);
}

HirExpr *deref_place_call(Tc *tc, HirExpr *place, Pos at) {
    return place_call(tc, place, false, at);
}

static const Type *unbuilt(Tc *tc, HirExpr *e, const HirExpr *operand,
                           bool excl, bool place_expr) {
    const Type *t = operand && operand->ty ? ty_prune(operand->ty) : NULL;
    char ts[192];

    if (!t || has_err(t)) {
        e->ty = t ? t : ty_err(tc->tctx);
        return e->ty;
    }
    ts[0] = '?';
    ts[1] = '\0';
    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    e->ty = ty_err(tc->tctx);
    if (place_expr)
        return tc_err(tc, e->pos, E_300,
                      excl ? "cannot dereference a value of type '%s': it does not satisfy DerefMut"
                           : "cannot dereference a value of type '%s': it does not satisfy Deref",
                      ts);
    return tc_err(tc, e->pos, E_300,
                  excl ? "cannot exclusively borrow a value of type '%s': it does not satisfy DerefMut"
                       : "cannot borrow a value of type '%s': it does not satisfy Deref",
                  ts);
}

/* The TC_SLOT_DEREF_ADJUST row: rewrite a sugar borrow or deref of a `Deref`
   type into its requirement call and return the resulting type. */
const Type *deref_adjust(Tc *tc, HirExpr *e, const Expect *ex) {
    HirExpr *operand, *built;
    bool excl = false, place_expr = false;
    uint32_t f2, hyg;
    const Node *ast;
    Pos pos;

    if (!tc || !e)
        return NULL;
    if (e->kind == HK_BORROW_CORE || e->kind == HK_DEREF_BI)
        return e->ty;
    if (!e->a) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "borrow or deref expression without an operand");
    }
    if (e->kind == HX_BORROW ||
        (e->kind == HX_UNARY && (e->op == UN_ADDR || e->op == UN_MUTADDR)))
        excl = e->op == UN_MUTADDR;
    else if (e->kind == HX_DEREF ||
             (e->kind == HX_UNARY && e->op == UN_DEREF)) {
        excl = ex && ex->cx == CX_EXCL;
        place_expr = true;
    } else
        return NULL;

    operand = e->a;
    built = place_expr ? place_call(tc, operand, excl, e->pos)
                       : mk_call(tc, operand, excl, e->pos);
    if (!built)
        return unbuilt(tc, e, operand, excl, place_expr);

    f2 = e->flags2;
    hyg = e->hyg;
    ast = e->ast;
    pos = e->pos;
    *e = *built;
    e->flags2 = f2;
    e->hyg = hyg;
    e->ast = ast;
    e->pos = pos;
    return e->ty;
}
