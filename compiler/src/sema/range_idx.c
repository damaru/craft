#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "syntax/ast.h"

/* declared in borrow.c; the exclusive-view path applies the same
   gc/unsafe gate as `^g` and `^*g`. (A declaration belongs in sema/sugar.h;
   that header was left untouched here.) */
bool tc_excl_gc_gate(Tc *tc, HirExpr *e, const HirExpr *place, const Type *t);

/* typeck D08: range indexing `a[lo..hi]`, `a[lo..=hi]`, `a[..hi]`, `a[lo..]`
   and `a[..]` (language.md §4.3, §6.7, Q106, Q139).

   The base rule is Q139: the base is a place, or an expression whose type is
   `slice`, `slice_mut` or `str`; an array value or library container value
   that is not a place is E306. A shared view of an array or `slice_mut` is
   `slice`, an exclusive view is `slice_mut`; `str` is always `str` and has no
   exclusive view (E003). A `mut` base or an exclusive context makes the view
   mutable, and a mutable view of a `ref` base, a shared `slice` or `str` is
   E003. Library types route through the prelude requirements AsSlice,
   AsSliceMut and AsStr with the implementation host; a type that implements both
   AsSlice and AsStr is E506. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static const Type *set_err(Tc *tc, HirExpr *e, const Type *t) {
    e->ty = (t && has_err(t)) ? t : ty_err(tc->tctx);
    return e->ty;
}

static bool int_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t) ||
           (t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT);
}

static const Type *bad_bound(Tc *tc, HirExpr *e, const char *which,
                             const Type *b) {
    char bs[192];

    ty_str_buf(tc->tctx, b, bs, sizeof bs);
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_300,
                  "%s bound of a range has type '%s', which is not an integer "
                  "type", which, bs);
}
typedef enum ViewKind { VK_ARRAY, VK_SLICE, VK_SLICE_MUT, VK_STR, VK_USER } ViewKind;

typedef struct ViewInfo {
    ViewKind kind;
    const Type *elem;               /* array/slice element, or the library type */
    const ConstTerm *len;           /* array length when constant */
    bool shared_only;               /* reached through ref */
    bool mut_base;                  /* reached through mut */
} ViewInfo;

/* ---- compile-time bounds (arrays only) ---- */

static bool const_form(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT:
    case HX_CHAR:
    case HX_DURATION:
        return true;
    case HX_DEF:
    case HX_QUAL:
    case HX_LOCAL:
        return e->def && e->def->kind == DK_CONST;
    case HX_UNARY:
        return e->op == UN_NEG && const_form(e->a);
    case HX_BINARY:
        return const_form(e->a) && const_form(e->b);
    default:
        return false;
    }
}

static bool const_value(Tc *tc, const HirExpr *e, uint64_t *v) {
    if (!e || !tc->ct || !tc->ct->eval_u64 || !const_form(e))
        return false;
    return tc->ct->eval_u64(tc->ct->self, e, v);
}

static const Type *bad_range(Tc *tc, HirExpr *e, const char *msg,
                             uint64_t a, uint64_t b, uint64_t c) {
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_300, msg, (unsigned long long)a,
                  (unsigned long long)b, (unsigned long long)c);
}

static const Type *check_const_range(Tc *tc, HirExpr *e, const ViewInfo *vi,
                                     bool inclusive) {
    uint64_t len, lo = 0, hi = 0, hi_excl;
    bool have_lo, have_hi;

    if (!vi->len || vi->len->k != CONST_VAL)
        return NULL;
    len = vi->len->val;
    if (len == 0)
        return bad_range(tc, e, "cannot range-index a zero-length array", 0, 0, 0);
    have_lo = const_value(tc, e->b, &lo);
    have_hi = const_value(tc, e->c, &hi);
    if (!have_hi) {
        if (have_lo && lo > len)
            return bad_range(tc, e,
                             "constant lower bound %llu is out of range for "
                             "an array of length %llu", lo, len, 0);
        return NULL;
    }
    if (inclusive) {
        if (hi == ~(uint64_t)0)
            return bad_range(tc, e,
                             "constant range end %llu is out of range for an "
                             "array of length %llu", hi, len, 0);
        hi_excl = hi + 1;
    } else {
        hi_excl = hi;
    }
    if (have_lo && lo > hi)
        return bad_range(tc, e,
                         "constant range lower bound %llu exceeds its upper "
                         "bound %llu", lo, hi, 0);
    if (hi_excl > len)
        return bad_range(tc, e,
                         "constant range %llu..%llu is out of range for an "
                         "array of length %llu", lo, hi_excl, len);
    if (have_lo && lo > len)
        return bad_range(tc, e,
                         "constant lower bound %llu is out of range for an "
                         "array of length %llu", lo, len, 0);
    return NULL;
}



static bool classify(Tc *tc, const Type *t, ViewInfo *vi) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_ARRAY:
        vi->kind = VK_ARRAY;
        vi->elem = t->elem;
        vi->len = t->len;
        return true;
    case TY_SLICE:
        vi->kind = VK_SLICE;
        vi->elem = t->elem;
        return true;
    case TY_SLICE_MUT:
        vi->kind = VK_SLICE_MUT;
        vi->elem = t->elem;
        return true;
    case TY_STR:
        vi->kind = VK_STR;
        vi->elem = ty_prim(tc->tctx, P_U8);
        return true;
    case TY_REF:
        if (!classify(tc, t->elem, vi))
            return false;
        vi->shared_only = true;
        return true;
    case TY_MUT:
        if (!classify(tc, t->elem, vi))
            return false;
        vi->mut_base = true;
        return true;
    case TY_OWN:
    case TY_GC:
        return classify(tc, t->elem, vi);
    default:
        vi->kind = VK_USER;
        vi->elem = t;
        return true;
    }
}

static const Region *base_region(Tc *tc, const Type *t) {
    t = ty_prune(t);
    if (t && t->rg &&
        (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_SLICE ||
         t->kind == TY_SLICE_MUT || t->kind == TY_STR))
        return t->rg;
    return region_elided(tc->tctx);
}

static const Type *mk_view(Tc *tc, HirExpr *e, bool inclusive, bool excl,
                           const Type *ty);

static HirTy *view_tyarg(Tc *tc, const Type *t, Pos at) {
    HirTy *h = hty_new(tc->sema, HT_NAME, at);

    h->ty = t;
    return h;
}

/* Rewrite a range index on a library type through its AsSlice/AsSliceMut
 * implementation:
 *
 *     { const vv = AsSlice.as_slice(&v); vv[lo..hi] }
 *
 * The synthetic binding keeps the receiver loan (on the whole place `v`)
 * alive for the body and gives the range-view lowering a slice local as its
 * base, which the built-in slice range rule already handles. */
static const Type *rewrite_user_view(Tc *tc, HirExpr *e, const Type *base_ty,
                                     const Type *res, const Region *rg,
                                     bool mutable, bool inclusive,
                                     const void *req, const char *opname) {
    Sema *s = tc->sema;
    Pos at = e->pos;
    const Type *elem = res ? ty_prune(res)->elem : NULL;
    bool is_str = res && ty_prune(res)->kind == TY_STR;
    bool excl = mutable && !is_str;
    HirExpr *borr, *call, *rd, *inner, *be;
    HirExpr **av;
    HirTys tyargs;
    HirExprs args;
    Sym op;
    char buf[40];
    HirDef *tmpdef;
    HirPat *pat;
    HirStmt *let;
    HirBlock *blk;
    HirScope *sc;

    if (!req || !opname || (!is_str && !elem))
        return NULL;
    borr = hir_mk_borrow(s, at, excl, e->a, !tc_is_place(e->a), BO_INDEX);
    if (!borr)
        return NULL;
    borr->pos = at;
    borr->ast = e->a ? e->a->ast : NULL;
    borr->ty = excl ? ty_mut(tc->tctx, rg, base_ty)
                    : ty_ref(tc->tctx, rg, base_ty);

    av = arena_alloc(s->arena, sizeof *av);
    av[0] = borr;
    args.v = av;
    args.n = 1;

    if (is_str) {
        tyargs.v = arena_alloc(s->arena, sizeof *tyargs.v);
        tyargs.v[0] = view_tyarg(tc, base_ty, at);
        tyargs.n = 1;
    } else {
        tyargs.v = arena_alloc(s->arena, 2 * sizeof *tyargs.v);
        tyargs.v[0] = view_tyarg(tc, base_ty, at);
        tyargs.v[1] = view_tyarg(tc, elem, at);
        tyargs.n = 2;
    }

    op = intern(tc->names, opname, strlen(opname));
    call = hir_mk_reqcall(s, at, req, op, tyargs, args, 0);
    if (!call)
        return NULL;
    call->pos = at;
    call->ast = e->ast;
    call->hyg = e->hyg;
    call->ty = res;

    snprintf(buf, sizeof buf, "asv%u", (unsigned)at.off);
    tmpdef = hdef_new(s, DK_LOCAL, intern(tc->names, buf, strlen(buf)),
                      at, tc->unit);
    tmpdef->ty = res;
    tmpdef->flags |= DF_GENERATED;
    tmpdef->parent = tc->fn;
    tmpdef->hyg = tc->fn ? tc->fn->hyg : 0;

    sc = scope_new(s, NULL, 4);
    sc->unit = tc->unit;
    scope_declare(sc, tmpdef);

    rd = hir_mk_local_fresh(s, at, tmpdef, res);
    pat = arena_alloc(s->arena, sizeof *pat);
    memset(pat, 0, sizeof *pat);
    pat->kind = HP_BIND;
    pat->pos = at;
    pat->ty = res;
    pat->def = tmpdef;

    let = arena_alloc(s->arena, sizeof *let);
    memset(let, 0, sizeof *let);
    let->kind = HS_LET;
    let->pos = at;
    let->pat = pat;
    let->def = tmpdef;
    let->init = call;

    inner = hexpr_new(s, HX_SLICEOP, at);
    inner->a = rd;
    inner->b = e->b;
    inner->c = e->c;
    inner->ast = e->ast;
    inner->hyg = e->hyg;
    inner->pos = at;

    /* Bind non-trivial range bounds to block locals before the view.  SIR
       evaluates those bindings into ordinary locals; the view fallback can
       then spell them, and a method-call bound such as `v.len()` is not
       re-evaluated or lost as an opaque {0} view. */
    {
        const HirExpr *bounds[2] = { e->b, e->c };
        HirStmt *blet[2] = { NULL, NULL };
        HirDef *bdef[2] = { NULL, NULL };
        HirExpr *brd[2] = { NULL, NULL };
        uint32_t count = 1, k;

        for (k = 0; k < 2; k++) {
            char bb[48];
            HirPat *bp;

            if (!bounds[k] || bounds[k]->ty == NULL)
                continue;
            snprintf(bb, sizeof bb, "asb%u_%u", (unsigned)at.off, k);
            bdef[k] = hdef_new(s, DK_LOCAL, intern(tc->names, bb, strlen(bb)),
                               at, tc->unit);
            bdef[k]->ty = bounds[k]->ty;
            bdef[k]->flags |= DF_GENERATED;
            bdef[k]->parent = tc->fn;
            bdef[k]->hyg = tc->fn ? tc->fn->hyg : 0;
            scope_declare(sc, bdef[k]);
            brd[k] = hir_mk_local_fresh(s, at, bdef[k], bounds[k]->ty);
            bp = arena_alloc(s->arena, sizeof *bp);
            memset(bp, 0, sizeof *bp);
            bp->kind = HP_BIND;
            bp->pos = at;
            bp->ty = bounds[k]->ty;
            bp->def = bdef[k];
            blet[k] = arena_alloc(s->arena, sizeof *blet[k]);
            memset(blet[k], 0, sizeof *blet[k]);
            blet[k]->kind = HS_LET;
            blet[k]->pos = at;
            blet[k]->pat = bp;
            blet[k]->def = bdef[k];
            blet[k]->init = (HirExpr *)bounds[k];
            count++;
        }
        if (brd[0]) inner->b = brd[0];
        if (brd[1]) inner->c = brd[1];
        (void)mk_view(tc, inner, inclusive, excl, res);

        blk = arena_alloc(s->arena, sizeof *blk);
        memset(blk, 0, sizeof *blk);
        blk->scope = sc;
        blk->stmts.v = arena_alloc(s->arena, count * sizeof *blk->stmts.v);
        count = 0;
        blk->stmts.v[count++] = let;
        if (blet[0]) blk->stmts.v[count++] = blet[0];
        if (blet[1]) blk->stmts.v[count++] = blet[1];
        blk->stmts.n = count;
        blk->tail = inner;
        blk->pos = at;
    }

    be = hexpr_new(s, HX_BLOCK, at);
    be->block = blk;
    be->ty = res;
    be->ast = e->ast;
    be->pos = at;
    be->hyg = e->hyg;
    *e = *be;
    return res;
}

static HirCore *core_new(Tc *tc, HirExpr *e, uint32_t kind) {
    HirCore *c = arena_alloc(tc->sema->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = kind;
    e->ext = c;
    return c;
}

static const Type *mk_view(Tc *tc, HirExpr *e, bool inclusive, bool excl,
                           const Type *ty) {
    HirCore *c;

    e->kind = HK_VIEW;
    e->ty = ty;
    c = core_new(tc, e, HK_VIEW);
    c->u.view.lo = e->b;
    c->u.view.hi = e->c;
    c->u.view.inclusive = inclusive;
    c->u.view.excl = excl;
    return ty;
}

/* ---- AsSlice / AsSliceMut / AsStr ---- */

static SatResult query2(Tc *tc, const void *req, const Type *T, Pos at,
                        const Type **out_elem) {
    const Type *args[2], *const *out = NULL;
    const void *sat = NULL;
    SatResult r;

    if (!req || !tc->sat || !tc->sat->query)
        return SAT_NOMATCH;
    args[0] = T;
    args[1] = ty_var(tc->tctx, VK_GENERAL, at, false);
    r = tc_sat_query(tc, req, args, 2, &out, &sat);
    if (r == SAT_MATCH && out_elem)
        *out_elem = ty_prune(out && out[1] ? out[1] : args[1]);
    return r;
}

static SatResult query1(Tc *tc, const void *req, const Type *T) {
    const Type *args[1], *const *out = NULL;
    const void *sat = NULL;

    if (!req || !tc->sat || !tc->sat->query)
        return SAT_NOMATCH;
    args[0] = T;
    return tc_sat_query(tc, req, args, 1, &out, &sat);
}

static const Type *view_stop(Tc *tc, HirExpr *e, const Type *T, SatResult r,
                             const char *req) {
    char ts[192];

    ty_str_buf(tc->tctx, T, ts, sizeof ts);
    e->ty = ty_err(tc->tctx);
    if (r == SAT_STUCK)
        return tc_err(tc, e->pos, E_505,
                      "range-index view of '%s' cannot be resolved yet: '%s' "
                      "is undecided", ts, req);
    if (r == SAT_WHERE_FAILED)
        return tc_err(tc, e->pos, E_505,
                      "range-index view of '%s': the where-clause of '%s' is "
                      "not implemented", ts, req);
    return tc_err(tc, e->pos, E_505,
                  "type '%s' does not implement '%s' for range indexing", ts,
                  req);
}

static const Type *user_view(Tc *tc, HirExpr *e, const Type *T,
                             const Region *rg, bool mut,
                             const void **out_req, const char **out_op) {
    const Type *elem = NULL;
    SatResult r, ra;

    if (out_req)
        *out_req = NULL;
    if (out_op)
        *out_op = NULL;
    if (mut) {
        const void *req = tc->wk ? tc->wk->req_as_slice_mut : NULL;

        r = query2(tc, req, T, e->pos, &elem);
        if (r == SAT_MATCH) {
            if (out_req)
                *out_req = req;
            if (out_op)
                *out_op = "as_slice_mut";
            return ty_slice(tc->tctx, rg, elem, true);
        }
        return view_stop(tc, e, T, r, "AsSliceMut");
    }
    r = query2(tc, tc->wk ? tc->wk->req_as_slice : NULL, T, e->pos, &elem);
    if (r == SAT_STUCK || r == SAT_WHERE_FAILED)
        return view_stop(tc, e, T, r, "AsSlice");
    if (r == SAT_MATCH) {
        ra = query1(tc, tc->wk ? tc->wk->req_as_str : NULL, T);
        if (ra == SAT_MATCH) {
            char ts[192];

            ty_str_buf(tc->tctx, T, ts, sizeof ts);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_506,
                          "range-index view of '%s' is implemented twice: the "
                          "type implements both AsSlice and AsStr", ts);
        }
        if (out_req)
            *out_req = tc->wk ? tc->wk->req_as_slice : NULL;
        if (out_op)
            *out_op = "as_slice";
        return ty_slice(tc->tctx, rg, elem, false);
    }
    ra = query1(tc, tc->wk ? tc->wk->req_as_str : NULL, T);
    if (ra == SAT_MATCH) {
        if (out_req)
            *out_req = tc->wk ? tc->wk->req_as_str : NULL;
        if (out_op)
            *out_op = "as_str";
        return ty_str(tc->tctx, rg);
    }
    if (ra == SAT_STUCK || ra == SAT_WHERE_FAILED)
        return view_stop(tc, e, T, ra, "AsStr");
    return view_stop(tc, e, T, SAT_NOMATCH, "AsSlice or AsStr");
}

/* ---- entry point ---- */

const Type *check_range_index(Tc *tc, HirExpr *e, const Expect *ex) {
    Expect sub;
    ViewInfo vi;
    const Type *base, *r;
    const Region *rg;
    bool excl, inclusive, mutable;

    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "range index without a base");
    }
    excl = ex && ex->cx == CX_EXCL;
    inclusive = e->ast && (e->ast->flags & NF_INCL);

    sub.ty = NULL;
    sub.cx = excl ? CX_EXCL : CX_SHARED;
    base = ty_prune(check_expr(tc, e->a, &sub));
    (void)(e->b ? check_expr(tc, e->b, NULL) : NULL);
    (void)(e->c ? check_expr(tc, e->c, NULL) : NULL);
    if (!base || has_err(base))
        return set_err(tc, e, base);
    if (e->b && e->b->ty) {
        const Type *lt = ty_prune(e->b->ty);

        if (has_err(lt))
            return set_err(tc, e, lt);
        if (!int_like(lt))
            return bad_bound(tc, e, "lower", lt);
    }
    if (e->c && e->c->ty) {
        const Type *ht = ty_prune(e->c->ty);

        if (has_err(ht))
            return set_err(tc, e, ht);
        if (!int_like(ht))
            return bad_bound(tc, e, "upper", ht);
    }

    memset(&vi, 0, sizeof vi);
    if (!classify(tc, base, &vi)) {
        r = tc_param_route(tc, e, PU_INDEX, base);
        if (r)
            return e->ty = r;
    }

    if (!tc_is_place(e->a) && base->kind != TY_SLICE &&
        base->kind != TY_SLICE_MUT && base->kind != TY_STR &&
        base->kind != TY_REF && base->kind != TY_MUT) {
        char ts[192];

        ty_str_buf(tc->tctx, base, ts, sizeof ts);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_306,
                      "range index of a value that is not a place and has "
                      "type '%s'", ts);
    }

    if (excl) {
        if (vi.shared_only) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_003,
                          "cannot take a mutable view through a shared "
                          "reference");
        }
        if (vi.kind == VK_STR) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_003,
                          "cannot take a mutable view of a str");
        }
        if (vi.kind == VK_SLICE) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_003,
                          "cannot take a mutable view of a shared slice");
        }
        if (tc_excl_gc_gate(tc, e, e->a, base)) {
            if (has_err(e->ty))
                return e->ty;
        } else if ((vi.kind == VK_ARRAY || vi.kind == VK_USER) &&
                   !vi.mut_base && !tc_place_mutable(e->a)) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_003,
                          "cannot take a mutable view of an immutable place");
        }
    }

    /* A view reached through `ref` stays shared even when some `mut` appears
       below it in the type (`ref(mut([4]T))`): `vi.shared_only` is not only a
       guard for the exclusive request above, it also keeps the implicit form
       from minting a `slice_mut` out of shared provenance (§10.4, "writing
       through a ref(T) borrow is error E003"). */
    mutable = vi.kind != VK_STR && (excl || vi.mut_base) && !vi.shared_only;
    rg = base_region(tc, base);

    if (vi.kind == VK_ARRAY) {
        r = check_const_range(tc, e, &vi, inclusive);
        if (r)
            return r;
    }

    switch (vi.kind) {
    case VK_ARRAY:
    case VK_SLICE:
    case VK_SLICE_MUT:
        r = ty_slice(tc->tctx, rg, vi.elem, mutable);
        break;
    case VK_STR:
        r = ty_str(tc->tctx, rg);
        break;
    case VK_USER: {
        const void *vreq = NULL;
        const char *vop = NULL;

        r = user_view(tc, e, vi.elem, rg, mutable, &vreq, &vop);
        if (!r)
            return e->ty ? e->ty : set_err(tc, e, NULL);
        if (!rewrite_user_view(tc, e, vi.elem, r, rg, mutable, inclusive,
                               vreq, vop)) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_399,
                          "range-index view of a library type cannot be rewritten");
        }
        return r;
    }
    default:
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "range index base kind %u", (unsigned)vi.kind);
    }
    return mk_view(tc, e, inclusive, mutable, r);
}
