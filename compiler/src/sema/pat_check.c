#include "sema/pat_int.h"

#include "base/codes.h"
#include "syntax/ast.h"

/* typeck C02: pattern dispatch and the leaf forms. pat_check peels one leading
   borrow from the scrutinee type (Q124, control-flow.md §2): `&s` gives
   mode BM_REF and `^s` gives BM_MUT, and every binder at that position takes
   the borrow-applied type. A child position receives its value type with the
   peeled mode inherited, so a nested aggregate under a borrow keeps binding
   through the outer borrow. The per-kind checkers C03-C05 receive the
   already-peeled type in cx->scrut and cx->mode.

   Every literal expression in a pattern is typed even on an error path: the
   HIR verifier aborts on a reachable untyped expression, which would replace
   the diagnostic with a compiler abort. */

static const Type *fail(Tc *tc, HirPat *p, unsigned code, const char *msg) {
    p->ty = ty_err(tc->tctx);
    return tc_err(tc, p->pos, code, "%s", msg);
}

/* One leading borrow is peeled from the type at a pattern position (Q124,
   control-flow.md §2). the type checker's bug was that the callers computed the binding
   mode from the *unpeeled* scrutinee and passed it in pre-set, so the peel
   below (guarded by BM_VALUE) never ran and cx->scrut stayed `ref(T)`: a
   `&s` scrutinee then typed binders `ref(ref(T))`, rejected a tuple pattern
   against `ref((A, B))` and reported every variant arm unreachable.
   The callers now pass BM_VALUE and this function owns the peel; the same
   one-level peel is applied to the column type the exhaustiveness engine
   splits (see peel_borrow in pat_ctor.c), so the matrix sees the shape this
   checker typed. A nested position inherits the peeled mode and its value
   type, so it does not peel again. */
static const Type *peel_borrow(const Type *t) {
    t = t ? ty_prune(t) : NULL;
    if (t && (t->kind == TY_REF || t->kind == TY_MUT))
        t = ty_prune(t->elem);
    return t;
}

static const Type *mode_ty(Tc *tc, BindMode mode, const Type *ty, const Region *rg) {
    switch (mode) {
    case BM_REF:
        return ty_ref(tc->tctx, rg, ty);
    case BM_MUT:
        return ty_mut(tc->tctx, rg, ty);
    case BM_VALUE:
    default:
        return ty;
    }
}

/* Gives a pattern position and its literals a type when the scrutinee type is
   already erroneous, so the verifier does not abort on an untyped node. */
static void type_untyped(Tc *tc, HirPat *p) {
    if (!p)
        return;
    p->ty = ty_err(tc->tctx);
    if (p->def && p->kind == HP_BIND)
        p->def->ty = p->ty;
    if (p->lit)
        (void)check_lit(tc, p->lit, NULL);
    if (p->lit2)
        (void)check_lit(tc, p->lit2, NULL);
    for (uint32_t i = 0; i < p->n; i++)
        type_untyped(tc, p->kids[i]);
}

static const Type *check_endpoint(PatCx *cx, HirExpr *e, const Type *base) {
    Tc *tc = cx->tc;
    Expect ex = { base, CX_VALUE };
    const Type *t;

    if (!e)
        return base;
    t = check_lit(tc, e, &ex);
    if (!t)
        t = check_expr(tc, e, &ex);
    if (!t) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    if (base && base->kind != TY_ERR)
        t = tc_coerce(tc, e, base);
    return t ? t : e->ty;
}

static bool const_int(const HirExpr *e, bool *neg, uint64_t *mag) {
    if (!e)
        return false;
    if (e->kind == HX_INT && !e->lit.u.i.overflow) {
        *neg = false;
        *mag = e->lit.u.i.mag;
        return true;
    }
    if (e->kind == HX_UNARY && e->op == UN_NEG && e->a &&
        e->a->kind == HX_INT && !e->a->lit.u.i.overflow) {
        *neg = true;
        *mag = e->a->lit.u.i.mag;
        return true;
    }
    return false;
}

/* A reversed range is E300. Only endpoints that are literal integers or
   chars are compared; anything else is left to C06's interval conversion. */
static bool range_reversed(const HirPat *p) {
    bool ln, hn;
    uint64_t lm, hm;

    if (p->lit && p->lit2 && p->lit->kind == HX_CHAR && p->lit2->kind == HX_CHAR)
        return p->lit->lit.u.ch > p->lit2->lit.u.ch;
    if (!const_int(p->lit, &ln, &lm) || !const_int(p->lit2, &hn, &hm))
        return false;
    if (lm == 0)
        ln = false;
    if (hm == 0)
        hn = false;
    if (!ln && !hn)
        return lm > hm;
    if (ln && hn)
        return lm < hm;
    return true;
}

static const Type *pat_lit(PatCx *cx, HirPat *p, const Type *base) {
    Tc *tc = cx->tc;
    const Type *lt;

    if (!p->lit)
        return fail(tc, p, E_300, "literal pattern has no value");
    lt = check_endpoint(cx, p->lit, base);
    if (base->kind == TY_ERR || (lt && lt->kind == TY_ERR))
        return ty_err(tc->tctx);
    p->ty = ty_prune(base);
    return p->ty;
}

static const Type *pat_range(PatCx *cx, HirPat *p, const Type *base) {
    Tc *tc = cx->tc;
    const Type *bt = ty_prune(base);
    bool ok;
    char ts[192];

    if (bt->kind == TY_ERR) {
        check_endpoint(cx, p->lit, base);
        check_endpoint(cx, p->lit2, base);
        return ty_err(tc->tctx);
    }
    ok = ty_is_int(bt) || ty_is_prim(bt, P_CHAR) || bt->kind == TY_VAR;
    check_endpoint(cx, p->lit, base);
    check_endpoint(cx, p->lit2, base);
    if (!ok) {
        ty_str_buf(tc->tctx, bt, ts, sizeof ts);
        p->ty = ty_err(tc->tctx);
        return tc_err(tc, p->pos, E_300,
                      "range pattern requires an integer or char type, found '%s'", ts);
    }
    if (range_reversed(p)) {
        p->ty = ty_err(tc->tctx);
        return tc_err(tc, p->pos, E_300,
                      "range pattern lower bound exceeds its upper bound");
    }
    p->ty = bt;
    return p->ty;
}

static const Type *pat_tuple(PatCx *cx, HirPat *p, const Type *base) {
    Tc *tc = cx->tc;
    bool bad = base->kind != TY_TUPLE;
    bool refutable = false;
    PatBinds *binds = cx->binds;

    if (bad && base->kind != TY_ERR) {
        char ts[192];

        ty_str_buf(tc->tctx, base, ts, sizeof ts);
        tc_err(tc, p->pos, E_300,
               "tuple pattern requires a tuple type, found '%s'", ts);
    }
    if (!bad && base->n != p->n) {
        tc_err(tc, p->pos, E_300,
               "tuple pattern has %u fields but the tuple type has %u",
               (unsigned)p->n, (unsigned)base->n);
        bad = true;
    }
    for (uint32_t i = 0; i < p->n; i++) {
        const Type *kt = base->kind == TY_TUPLE && i < base->n
                             ? base->kids[i]
                             : ty_err(tc->tctx);
        PatCx kid = { tc, kt, cx->mode, false, false, binds };
        const Type *ct = pat_check(&kid, p->kids[i]);

        if (kid.refutable || (ct && ct->kind == TY_ERR))
            refutable = true;
    }
    cx->refutable = refutable;
    if (bad) {
        p->ty = ty_err(tc->tctx);
        return p->ty;
    }
    p->ty = base;
    return p->ty;
}

BindMode pat_bind_mode(const Type *scrut) {
    if (!scrut)
        return BM_VALUE;
    scrut = ty_prune(scrut);
    if (scrut->kind == TY_REF)
        return BM_REF;
    if (scrut->kind == TY_MUT)
        return BM_MUT;
    return BM_VALUE;
}

void pat_bind_add(PatCx *cx, HirDef *var, const Type *ty) {
    PatBind b;

    if (!cx || !var)
        return;
    var->ty = ty;
    if (!cx->binds)
        return;
    b.var = var;
    b.ty = ty;
    b.mode = cx->mode;
    vec_push(&cx->binds->v, b);
}

const Type *pat_check(PatCx *cx, HirPat *p) {
    Tc *tc;
    const Type *raw, *base, *ty;
    const Region *rg;
    BindMode mode;
    bool bad = false;

    if (!p)
        return NULL;
    if (!cx || !cx->tc)
        return NULL;
    tc = cx->tc;
    cx->refutable = false;

    raw = cx->scrut ? ty_prune(cx->scrut) : NULL;
    if (!raw) {
        type_untyped(tc, p);
        p->ty = ty_err(tc->tctx);
        return p->ty;
    }

    base = raw;
    mode = cx->mode;
    rg = region_elided(tc->tctx);
    if (mode == BM_VALUE && (raw->kind == TY_REF || raw->kind == TY_MUT)) {
        mode = raw->kind == TY_REF ? BM_REF : BM_MUT;
        rg = raw->rg;
        base = peel_borrow(raw);
    } else if (mode == BM_VALUE && raw->kind == TY_OWN) {
        /* A variant/struct payload binding of own(T) moves the owner into
           its binder (or drops it for `_`), as in `match r { Ok(p) => ...
           }` for a Result(own(T), T).  An owned value matched directly is
           not destructured; match through `&x` or `^x` instead. */
        if (!cx->payload_bind || (p->kind != HP_BIND && p->kind != HP_WILD)) {
            (void)tc_err(tc, p->pos, E_300,
                         "cannot match an owned value; match &x or ^x");
            bad = true;
            base = raw->elem;
        } else {
            base = raw;
        }
    }
    cx->scrut = base;
    cx->mode = mode;

    if (base->kind == TY_ERR) {
        type_untyped(tc, p);
        p->ty = ty_err(tc->tctx);
        return p->ty;
    }

    switch (p->kind) {
    case HP_ERR:
        ty = ty_err(tc->tctx);
        break;
    case HP_WILD:
        p->ty = base;
        ty = base;
        break;
    case HP_BIND: {
        const Type *visible = mode_ty(tc, mode, base, rg);

        pat_bind_add(cx, p->def, visible);
        p->ty = visible;
        ty = visible;
        break;
    }
    case HP_LIT:
        cx->refutable = true;
        ty = pat_lit(cx, p, base);
        break;
    case HP_RANGE:
        cx->refutable = true;
        ty = pat_range(cx, p, base);
        break;
    case HP_TUPLE:
        ty = pat_tuple(cx, p, base);
        break;
    case HP_VARIANT:
        ty = pat_check_variant(cx, p);
        break;
    case HP_STRUCT:
        ty = pat_check_struct(cx, p);
        break;
    case HP_OR:
        ty = pat_check_or(cx, p);
        break;
    case HP_CONST:
    case HP_REF:
    case HP_OTHER:
    default:
        ty = fail(tc, p, E_300, "unsupported pattern form");
        cx->refutable = true;
        break;
    }

    if (bad || !ty)
        p->ty = ty_err(tc->tctx);
    else
        p->ty = ty;
    return p->ty;
}
