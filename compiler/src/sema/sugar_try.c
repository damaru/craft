#include "sema/tc.h"
#include "dyn/dyn.h"
#include "sema/tc_chain.h"

#include <stdio.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "sema/interface.h"
#include "sema/scope.h"

/* typeck D10: postfix `?` (spec/errors.md §2.2, Q126, Q169).
 *
 * `e?` is rewritten in place to the match of the plan's typed HIR:
 *
 *     match e {
 *         Ok(v) => v,
 *         Err(x) => return Err(convert(x)),
 *     }
 *
 * and the analogous `Some(v) => v, None => return None` for Option. The
 * result type of the function is compared with the operand first (Q169): the
 * identity case builds no requirement call at all. Otherwise the error is
 * converted through the prelude `ErrFrom` requirement (spelled `ErrFrom` in
 * the specification), and a missing satisfaction is E505 at the `?`.
 *
 * A `?` inside a defer body is rejected by stmt.c's scan_expr with E300
 * before this checker runs; that node already carries TY_ERR and must not get
 * a second diagnostic.
 */

enum { TRY_OPTION = 1, TRY_RESULT = 2 };

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool is_void(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

/* The enclosing function's result type: the body's expectation, else the
   signature (the same rule stmt.c's result_ty uses). */
static const Type *fn_result(Tc *tc) {
    if (tc->expect && tc->expect->ty)
        return tc->expect->ty;
    if (tc->fn && tc->fn->ty && tc->fn->ty->kind == TY_FN)
        return tc->fn->ty->elem;
    return NULL;
}

static bool same_decl(const HirDef *a, const HirDef *b) {
    return a == b || (a && b && a->name && a->name == b->name &&
                      a->ast && a->ast == b->ast);
}

static const void *req_of(Tc *tc) {
    const void *req = tc->wk ? tc->wk->req_errfrom : NULL;

    if (!req && tc->sema)
        req = wk_get(tc->sema, WK_ERRFROM);
    return req;
}

/* The prelude enum behind t: TRY_OPTION, TRY_RESULT or 0. */
static int enum_kind(Tc *tc, const Type *t, const HirDef **out) {
    const HirDef *d;
    const HirDef *option, *result;

    t = ty_prune(t);
    if (out)
        *out = NULL;
    if (!t || t->kind != TY_ADT || !t->decl)
        return 0;
    d = t->decl;
    option = tc->wk ? tc->wk->option : NULL;
    result = tc->wk ? tc->wk->result : NULL;
    if (!option && tc->sema)
        option = wk_get(tc->sema, WK_OPTION);
    if (!result && tc->sema)
        result = wk_get(tc->sema, WK_RESULT);
    if (out)
        *out = d;
    if (same_decl(d, option))
        return TRY_OPTION;
    if (same_decl(d, result))
        return TRY_RESULT;
    return 0;
}

static const HirDef *variant_at(const HirDef *en, uint32_t idx) {
    if (!en || !en->as.en.variants.n || idx >= en->as.en.variants.n)
        return NULL;
    return en->as.en.variants.v[idx];
}

/* The instantiated payload of variant `vi` (NULL for a void payload). */
static const Type *variant_payload(Tc *tc, const Type *inst, uint32_t vi) {
    const TyHost *h = tyctx_host(tc->tctx);

    if (!inst || inst->kind != TY_ADT)
        return NULL;
    if (h && h->variant_nfields && h->variant_field) {
        if (h->variant_nfields(h->self, inst, vi) == 0)
            return NULL;
        return h->variant_field(h->self, inst, vi, 0);
    }
    return NULL;
}

static const Type *fail(Tc *tc, HirExpr *e, unsigned code, const char *fmt,
                        const char *a, const char *b) {
    const Type *t = tc_err(tc, e->pos, code, fmt, a, b);

    e->ty = t;
    return t;
}

static bool type_eq(Tc *tc, const Type *a, const Type *b, Pos at) {
    a = ty_prune(a);
    b = ty_prune(b);
    if (!a || !b)
        return false;
    if (a == b || a->shape == b->shape)
        return true;
    if (tc->infer &&
        (((a->flags | b->flags) & TF_HAS_VAR) != 0))
        return tc_unify(tc, a, b, (InferOrigin){ at, "'?' error" });
    return false;
}

static HirDef *mk_local(Tc *tc, const char *prefix, Pos at, const Type *ty) {
    char buf[32];
    HirDef *d;

    snprintf(buf, sizeof buf, "%s%u", prefix, (unsigned)at.off);
    d = hdef_new(tc->sema, DK_LOCAL, intern(tc->names, buf, strlen(buf)),
                 at, tc->unit);
    d->ty = ty;
    d->flags |= DF_GENERATED;
    d->parent = tc->fn;
    d->hyg = tc->fn ? tc->fn->hyg : 0;
    return d;
}

/* The scrutinee is read by value. check_match's place context is CX_EXCL,
   which suppresses check_expr's own use-mode recording, so `?` records it
   here: borrowck needs to know whether the propagated value was copied or moved. */
static void mark_read_use(Tc *tc, HirExpr *e) {
    const Type *t = e ? ty_prune(e->ty) : NULL;
    bool place;

    if (!e || !t || t->kind == TY_ERR || t->kind == TY_VAR)
        return;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
    case HK_FIELD_TUPLE:
        place = true;
        break;
    case HX_MEMBER:
        place = !e->def || e->def->kind != DK_METHOD;
        break;
    case HX_DEF:
    case HX_QUAL:
        place = e->def && e->def->kind == DK_VAR;
        break;
    default:
        place = false;
        break;
    }
    if (!place)
        return;
    e->flags2 = (e->flags2 & ~(uint32_t)F2_USE_MASK) |
                (ty_is_copy(tc->tctx, t) ? (uint32_t)F2_USE_COPY
                                         : (uint32_t)F2_USE_MOVE);
}

static HirExpr *local_read(Tc *tc, HirDef *d, Pos at) {
    HirExpr *e = hir_mk_local_fresh(tc->sema, at, d, d->ty);
    const Type *t = ty_prune(d->ty);

    e->flags2 = (t && ty_is_copy(tc->tctx, t)) ? F2_USE_COPY : F2_USE_MOVE;
    return e;
}

static HirPat *mk_pat(Tc *tc, Pos at, HirPatKind kind, const Type *ty,
                      const HirDef *def) {
    HirPat *p = arena_alloc(tyctx_arena(tc->tctx), sizeof *p);

    memset(p, 0, sizeof *p);
    p->kind = kind;
    p->pos = at;
    p->ty = ty;
    p->def = (HirDef *)def;
    return p;
}

/* An HP_VARIANT pattern with at most one binder for its single payload. */
static HirPat *variant_pat(Tc *tc, Pos at, const Type *inst, const HirDef *v,
                           const Type *payload, HirDef *bind) {
    HirPat *p = mk_pat(tc, at, HP_VARIANT, inst, v);

    if (payload && bind) {
        p->kids = arena_alloc(tyctx_arena(tc->tctx), sizeof *p->kids);
        p->kids[0] = mk_pat(tc, at, HP_BIND, payload, bind);
        p->n = 1;
    }
    return p;
}

/* A variant construction node (no hir_mk_variant builder exists; variant.c
   builds the same payload directly, as the plan allows). */
static HirExpr *mk_variant(Tc *tc, Pos at, const HirDef *en, uint32_t vi,
                           HirExpr *arg, const Type *ty) {
    HirExpr *e = hexpr_new(tc->sema, (HirExprKind)HK_VARIANT, at);
    HirCore *c = arena_alloc(tyctx_arena(tc->tctx), sizeof *c);

    memset(c, 0, sizeof *c);
    e->name = variant_at(en, vi) ? variant_at(en, vi)->name : 0;
    e->ty = ty;
    c->kind = HK_VARIANT;
    c->u.variant.decl = en;
    c->u.variant.variant = vi;
    e->ext = c;
    if (arg) {
        e->list.v = arena_alloc(tc->sema->arena, sizeof *e->list.v);
        e->list.v[0] = arg;
        e->list.n = 1;
    }
    return e;
}

static HirExpr *empty_void_block(Tc *tc, Pos at) {
    HirBlock *b = arena_alloc(tc->sema->arena, sizeof *b);
    HirExpr *e = hexpr_new(tc->sema, HX_BLOCK, at);

    memset(b, 0, sizeof *b);
    b->pos = at;
    e->block = b;
    e->ty = ty_prim(tc->tctx, P_VOID);
    return e;
}

/* `{ return val; }` as the early-exit arm body. This is the explicit early
   exit borrowck sees (Q140 drops run on it like any return). */
static HirExpr *return_block(Tc *tc, Pos at, HirExpr *val) {
    HirStmt *st = arena_alloc(tc->sema->arena, sizeof *st);
    HirBlock *b = arena_alloc(tc->sema->arena, sizeof *b);
    HirExpr *e = hexpr_new(tc->sema, HX_BLOCK, at);

    memset(st, 0, sizeof *st);
    st->kind = HS_RETURN;
    st->pos = at;
    st->e = val;
    memset(b, 0, sizeof *b);
    b->pos = at;
    b->stmts.v = arena_alloc(tc->sema->arena, sizeof *b->stmts.v);
    b->stmts.v[0] = st;
    b->stmts.n = 1;
    e->block = b;
    e->ty = ty_prim(tc->tctx, P_VOID);
    return e;
}

static HirTy *tyarg_of(Tc *tc, const Type *t, Pos at) {
    HirTy *h = hty_new(tc->sema, HT_NAME, at);

    h->ty = t;
    return h;
}

/* Check a satisfaction for an error-conversion requirement R(E, F). The
   host answers first; the local scan keeps the level-0 (pre-generics) path
   working. */
static bool req_sat(Tc *tc, const void *req, const Type *e, const Type *f,
                    Pos at) {
    const Type *args[2];

    if (!req)
        return false;
    args[0] = e;
    args[1] = f;
    if (tc->sat && tc->sat->query) {
        const Type *const *out = NULL;
        const void *sat = NULL;
        SatResult r = tc->sat->query(tc->sat->self, tc->tctx, req, args, 2,
                                     &out, &sat);

        if (r == SAT_MATCH || r == SAT_STUCK)
            return true;
    }
    if (!tc->sema)
        return false;
    for (uint32_t u = 0; u < tc->sema->nunits; u++) {
        HirUnit *unit = tc->sema->units[u];
        HirDefs *lists[2];

        if (!unit)
            continue;
        lists[0] = &unit->items;
        lists[1] = &unit->hidden;
        for (uint32_t l = 0; l < 2; l++)
            for (uint32_t i = 0; i < lists[l]->n; i++) {
                HirDef *it = lists[l]->v[i];
                const Type *a0, *a1;

                if (!it || it->kind != DK_SATISFY || it->as.sat.req != req)
                    continue;
                if (it->as.sat.args.n < 2)
                    continue;
                a0 = it->as.sat.args.v[0]->ty;
                a1 = it->as.sat.args.v[1]->ty;
                if (!a0)
                    a0 = ty_elab(tc, it->as.sat.args.v[0], TYOF_LOCAL);
                if (!a1)
                    a1 = ty_elab(tc, it->as.sat.args.v[1], TYOF_LOCAL);
                if (a0 && a1 && type_eq(tc, a0, e, at) &&
                    type_eq(tc, a1, f, at))
                    return true;
            }
    }
    return false;
}

/* The `From` requirement visible to this unit (declared locally or pub in an
   imported module, under any alias). `?` consults it after ErrFrom misses;
   no blanket satisfaction is written because it would overlap every concrete
   ErrFrom satisfaction (rules.md H.2). */
static const void *from_req_of(Tc *tc) {
    Sym sym;
    HirDef *d;

    if (!tc || !tc->unit || !tc->names)
        return NULL;
    sym = intern(tc->names, "From", 4);
    if (tc->unit->scope) {
        d = scope_member(tc->unit->scope, sym);
        if (d && d->kind == DK_REQ)
            return d;
    }
    for (uint32_t i = 0; i < tc->unit->nimports; i++) {
        struct ImportRec *ir = &tc->unit->imports[i];
        Module *m = ir->mod;
        Exports *exp = m ? m->exp : NULL;

        if (exp && exp->pub) {
            d = scope_member(exp->pub, sym);
            if (d && d->kind == DK_REQ)
                return d;
        }
        if (m && m->unit && m->unit->scope) {
            d = scope_member(m->unit->scope, sym);
            if (d && d->kind == DK_REQ)
                return d;
        }
    }
    return NULL;
}

static HirExpr *convert_err(Tc *tc, HirExpr *arg, const Type *f,
                            const Type *e, Pos at) {
    const void *req = req_of(tc);
    const char *opname = "from_err";
    bool have = req_sat(tc, req, e, f, at);
    HirExpr *call;
    HirTys tyargs;
    HirExprs args;

    if (!have) {
        const void *fr = from_req_of(tc);

        if (fr && req_sat(tc, fr, e, f, at)) {
            req = fr;
            opname = "from";
            have = true;
        }
    }
    tyargs.v = arena_alloc(tc->sema->arena, 2 * sizeof *tyargs.v);
    tyargs.v[0] = tyarg_of(tc, e, at);
    tyargs.v[1] = tyarg_of(tc, f, at);
    tyargs.n = 2;
    args.v = arena_alloc(tc->sema->arena, sizeof *args.v);
    args.v[0] = arg;
    args.n = 1;
    call = hir_mk_reqcall(tc->sema, at, req,
                          intern(tc->names, opname, strlen(opname)), tyargs,
                          args, 0);
    call->ty = e;
    if (!have) {
        char es[192], fs[192];

        ty_str_buf(tc->tctx, ty_prune(e), es, sizeof es);
        ty_str_buf(tc->tctx, ty_prune(f), fs, sizeof fs);
        (void)tc_err(tc, at, E_505,
                     "no satisfaction for ErrFrom('%s', '%s') or From('%s', '%s') at '?'",
                     es, fs, es, fs);
    }
    return call;
}

const Type *check_try(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *want, *op, *t, *f;
    const HirDef *oen = NULL, *ren = NULL;
    HirDef *bind = NULL;
    HirExpr *argty;
    HirArm *arms;
    HirPat *pat;
    HirExpr *body, *val, *scrut;
    Expect sx;
    bool pre;
    int ok, rk;
    uint32_t sidx, eidx;

    (void)ex;
    if (!tc || !e)
        return NULL;

    /* stmt.c's defer scan marks the node before typing; the operand still
       needs a type for the verifier, and the node keeps its one E300. */
    pre = e->ty && has_err(e->ty);
    sx.ty = NULL;
    sx.cx = pre ? CX_VALUE : CX_EXCL;
    scrut = e->a;
    op = scrut ? check_expr(tc, scrut, &sx) : NULL;
    if (pre)
        return e->ty;
    if (!op) {
        e->ty = tc->tctx ? ty_err(tc->tctx) : NULL;
        return tc_err(tc, e->pos, E_300, "'?' has no operand");
    }
    op = ty_prune(op);
    if (has_err(op)) {
        e->ty = op;
        return op;
    }
    mark_read_use(tc, scrut);

    want = fn_result(tc);
    if (!want) {
        char os[192];

        ty_str_buf(tc->tctx, op, os, sizeof os);
        return fail(tc, e, E_300,
                    "'?' of '%s' is not in a function returning Option or Result%s",
                    os, "");
    }
    want = ty_prune(want);
    if (has_err(want)) {
        e->ty = want;
        return want;
    }

    ok = enum_kind(tc, op, &oen);
    rk = enum_kind(tc, want, &ren);
    if (!ok) {
        char os[192];

        ty_str_buf(tc->tctx, op, os, sizeof os);
        return fail(tc, e, E_300,
                    "'?' requires an Option or Result operand, found '%s'%s",
                    os, "");
    }
    if (!rk) {
        char ws[192];

        if (want->kind == TY_VAR)
            return fail(tc, e, E_300,
                        "'?' is in a function whose result is not Option or Result%s%s",
                        "", "");
        ty_str_buf(tc->tctx, want, ws, sizeof ws);
        return fail(tc, e, E_300,
                    "'?' is in a function returning '%s', not Option or Result%s",
                    ws, "");
    }
    if (ok != rk)
        return fail(tc, e, E_300,
                    "'?' cannot convert between Option and Result; use ok_or or ok%s",
                    "", "");


    /* Option: None = 0, Some = 1. Result: Ok = 0, Err = 1. */
    sidx = (rk == TRY_OPTION) ? 1 : 0;
    eidx = (rk == TRY_OPTION) ? 0 : 1;

    t = variant_payload(tc, op, sidx);
    if (!t)
        t = ty_prim(tc->tctx, P_VOID);

    /* Success arm: Ok(v) => v / Some(v) => v. */
    if (is_void(t)) {
        pat = variant_pat(tc, e->pos, op, variant_at(oen, sidx), NULL, NULL);
        body = empty_void_block(tc, e->pos);
    } else {
        bind = mk_local(tc, "v", e->pos, t);
        pat = variant_pat(tc, e->pos, op, variant_at(oen, sidx), t, bind);
        body = local_read(tc, bind, e->pos);
    }

    arms = arena_alloc(tc->sema->arena, 2 * sizeof *arms);
    arms[0] = *hir_arm_new(tc->sema, pat, NULL, body, NULL, e->pos);

    /* Early-exit arm: Err(x) => return Err(convert(x)) / None => return None. */
    if (rk == TRY_OPTION) {
        pat = variant_pat(tc, e->pos, op, variant_at(oen, eidx), NULL, NULL);
        val = mk_variant(tc, e->pos, ren, eidx, NULL, want);
    } else {
        f = variant_payload(tc, op, eidx);
        if (!f)
            f = ty_prim(tc->tctx, P_VOID);
        if (is_void(f)) {
            bind = NULL;
            pat = variant_pat(tc, e->pos, op, variant_at(oen, eidx),
                              NULL, NULL);
            argty = NULL;
        } else {
            bind = mk_local(tc, "e", e->pos, f);
            pat = variant_pat(tc, e->pos, op, variant_at(oen, eidx), f,
                              bind);
            argty = local_read(tc, bind, e->pos);
        }
        if (argty && variant_payload(tc, want, eidx) &&
            type_eq(tc, f, variant_payload(tc, want, eidx), e->pos))
            val = argty;
        else if (argty && variant_payload(tc, want, eidx))
            val = convert_err(tc, argty, f, variant_payload(tc, want, eidx),
                              e->pos);
        else
            val = NULL;
        val = mk_variant(tc, e->pos, ren, eidx, val, want);
    }
    body = return_block(tc, e->pos, val);
    arms[1] = *hir_arm_new(tc->sema, pat, NULL, body, NULL, e->pos);

    /* Rewrite the sugar node in place to the match of the plan. */
    e->kind = HX_MATCH;
    e->a = scrut;
    e->arms = arms;
    e->narms = 2;
    e->ext = NULL;
    e->list.v = NULL;
    e->list.n = 0;
    e->ty = t;
    return t;
}
