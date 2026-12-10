#include "sema/tc.h"

#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/pat_int.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"

/* M3d D11: `or` and `or else` (spec/errors.md §2.3, Q126, Q161).
 *
 * Both forms rewrite in place to the plan's match (Requirement 35):
 *
 *     e or fallback        => match e { Some(v) => v, None => fallback }
 *                             match e { Ok(v) => v,   Err(_) => fallback }
 *     e or else (p) { ... } => match e { Ok(v) => v, Err(p) => { ... } }
 *     e or else { ... }     => match e { Some(v) => v, None => { ... } }
 *
 * The handler's `return`, `break` and `continue` leave the enclosing function
 * or loop because the block is an arm body, not a closure.  A `void` payload
 * block needs no tail (Q161): the success arm reads no value and the arm body
 * is an empty block of type `void`.
 *
 * The fallback and the handler are ordinary expressions: no trap is invented
 * for `None` or `Err`.  The spec's `expr or fallback` section defines a
 * short-circuit fallback, and the plan's Requirement 35 repeats it, so the
 * fallback is evaluated only on the failure path and the result is `T`.
 *
 * The checker types the operand once and then types the two arms itself,
 * following match.c's scoping and join rules.  It does not call check_match,
 * which would type the operand a second time (and could duplicate diagnostics
 * from an operand that had already been rewritten by its own checker).
 */

enum { OR_OPTION = 1, OR_RESULT = 2 };

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool is_void(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

static bool same_decl(const HirDef *a, const HirDef *b) {
    return a == b || (a && b && a->name && a->name == b->name &&
                      a->ast && a->ast == b->ast);
}

static const HirDef *wk_def(Tc *tc, WkId id) {
    if (tc->sema)
        return wk_get(tc->sema, id);
    return NULL;
}

/* The prelude enum behind t: OR_OPTION, OR_RESULT or 0. */
static int enum_kind(Tc *tc, const Type *t, const HirDef **out) {
    const HirDef *option, *result;

    t = ty_prune(t);
    if (out)
        *out = NULL;
    if (!t || t->kind != TY_ADT || !t->decl)
        return 0;
    option = tc->wk ? (const HirDef *)tc->wk->option : NULL;
    result = tc->wk ? (const HirDef *)tc->wk->result : NULL;
    if (!option)
        option = wk_def(tc, WK_OPTION);
    if (!result)
        result = wk_def(tc, WK_RESULT);
    if (out)
        *out = t->decl;
    if (same_decl(t->decl, option))
        return OR_OPTION;
    if (same_decl(t->decl, result))
        return OR_RESULT;
    return 0;
}

static const HirDef *variant_at(const HirDef *en, uint32_t idx) {
    if (!en || !en->as.en.variants.n || idx >= en->as.en.variants.n)
        return NULL;
    return en->as.en.variants.v[idx];
}

/* A payload HirTy may still be unelaborated when the enum declaration's own
   type was built earlier by a type use (tc_item_enum then returns on ->ty
   without visiting the payloads).  The ADT host would report a field count
   but no field type, so elaborate them here in the enum's unit. */
static void ensure_payloads(Tc *tc, const HirDef *en) {
    HirUnit *u0;

    if (!en || en->kind != DK_ENUM)
        return;
    u0 = tc->unit;
    tc->unit = (HirUnit *)en->unit;
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        const HirDef *v = en->as.en.variants.v[i];

        for (uint32_t k = 0; v && k < v->as.variant.payload.n; k++)
            if (v->as.variant.payload.v[k] && !v->as.variant.payload.v[k]->ty)
                (void)ty_elab(tc, v->as.variant.payload.v[k], TYOF_LOCAL);
    }
    tc->unit = u0;
}

/* The instantiated payload of variant vi (NULL for a void payload). */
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

static const Type *fail(Tc *tc, HirExpr *e, unsigned code, const char *msg) {
    const Type *t = tc_err(tc, e->pos, code, "%s", msg);

    e->ty = t;
    return t;
}

static HirDef *mk_local(Tc *tc, Pos at, const Type *ty) {
    char buf[32];
    HirDef *d;

    snprintf(buf, sizeof buf, "or%u", (unsigned)at.off);
    d = hdef_new(tc->sema, DK_LOCAL, intern(tc->names, buf, strlen(buf)),
                 at, tc->unit);
    d->ty = ty;
    d->flags |= DF_GENERATED;
    d->parent = tc->fn;
    d->hyg = tc->fn ? tc->fn->hyg : 0;
    return d;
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

/* An HP_VARIANT pattern with an optional single child pattern. */
static HirPat *variant_pat(Tc *tc, Pos at, const Type *inst, const HirDef *v,
                           HirPat *child) {
    HirPat *p = mk_pat(tc, at, HP_VARIANT, inst, v);

    if (child) {
        p->kids = arena_alloc(tyctx_arena(tc->tctx), sizeof *p->kids);
        p->kids[0] = child;
        p->n = 1;
    }
    return p;
}

static HirExpr *local_read(Tc *tc, HirDef *d, Pos at) {
    HirExpr *e = hir_mk_local_fresh(tc->sema, at, d, d->ty);
    const Type *t = ty_prune(d->ty);

    e->flags2 = (t && ty_is_copy(tc->tctx, t)) ? F2_USE_COPY : F2_USE_MOVE;
    return e;
}

static HirExpr *empty_void_block(Tc *tc, Pos at) {
    HirBlock *b = arena_alloc(tyctx_arena(tc->tctx), sizeof *b);
    HirExpr *e = hexpr_new(tc->sema, HX_BLOCK, at);

    memset(b, 0, sizeof *b);
    b->pos = at;
    e->block = b;
    e->ty = ty_prim(tc->tctx, P_VOID);
    return e;
}

/* The scrutinee is read by value.  The match uses CX_EXCL, which suppresses
   check_expr's own use-mode recording, so the copy/move M5 needs is recorded
   here (the same rule D10's `?` uses). */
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

/* Divergence, as ctl_if.c and match.c define it: a tail expression counts, a
   block that ends in return/break/continue/goto or a diverging call does not
   fall through. */
static bool block_diverges(Tc *tc, const HirBlock *b);
static bool expr_diverges(Tc *tc, const HirExpr *e);

static bool stmt_diverges(Tc *tc, const HirStmt *st) {
    if (!st)
        return false;
    switch (st->kind) {
    case HS_RETURN:
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_GOTO:
        return true;
    case HS_EXPR:
        return expr_diverges(tc, st->e);
    case HS_IF:
        return st->els && block_diverges(tc, st->then) &&
               block_diverges(tc, st->els);
    case HS_BLOCK:
    case HS_UNSAFE:
        return block_diverges(tc, st->then);
    default:
        return false;
    }
}

static bool block_diverges(Tc *tc, const HirBlock *b) {
    if (!b)
        return false;
    if (b->tail)
        return expr_diverges(tc, b->tail);
    if (b->stmts.n == 0)
        return false;
    return stmt_diverges(tc, b->stmts.v[b->stmts.n - 1]);
}

static bool expr_diverges(Tc *tc, const HirExpr *e) {
    if (!e)
        return false;
    if (tc_expr_diverges(tc, e))
        return true;
    switch (e->kind) {
    case HX_BLOCK:
        return block_diverges(tc, e->block);
    case HX_IF:
        return e->c && expr_diverges(tc, e->b) && expr_diverges(tc, e->c);
    case HX_MATCH: {
        uint32_t i;

        if (!e->narms)
            return false;
        for (i = 0; i < e->narms; i++)
            if (!expr_diverges(tc, e->arms[i].body))
                return false;
        return true;
    }
    default:
        return false;
    }
}

static const Type *join(Tc *tc, const Type *a, const Type *b, Pos at) {
    if (!a)
        return b;
    if (!b)
        return a;
    if (has_err(a))
        return a;
    if (has_err(b))
        return b;
    if (a == b || a->shape == b->shape)
        return a;
    if (tc->infer) {
        if (infer_unify(tc->infer, a, b, (InferOrigin){ at, "or arm" }))
            return ty_prune(b);
        return ty_err(tc->tctx);
    }
    return tc_err(tc, at, E_300, "'or' arms have different types");
}

/* Type the two arms, binding each pattern's binders for its body.  This is
 * match.c's arm loop without exhaustiveness, which a Some/None or Ok/Err
 * match cannot fail. */
static const Type *type_arms(Tc *tc, HirExpr *m, const Expect *ex) {
    const Type *scrut = m->a ? ty_prune(m->a->ty) : NULL;
    const Type *res = NULL;
    bool have = false;
    Expect bex;
    bool value;
    bool all_diverge = true;
    uint32_t i;

    value = !(ex && ex->ty && ty_is_prim(ty_prune(ex->ty), P_VOID));
    bex.ty = ex ? ex->ty : NULL;
    bex.cx = CX_VALUE;

    for (i = 0; i < m->narms; i++) {
        HirArm *arm = &m->arms[i];
        PatBinds binds = { 0 };
        PatCx cx;
        const Type *bt;
        uint32_t j;

        cx.tc = tc;
        cx.scrut = scrut;
        cx.mode = pat_bind_mode(scrut);
        cx.refutable = false;
        cx.binds = &binds;

        tc_scope_push(tc);
        (void)pat_check(&cx, arm->pat);
        for (j = 0; j < binds.v.n; j++)
            if (binds.v.v[j].var)
                tc_scope_bind(tc, binds.v.v[j].var);

        bt = ty_prune(check_expr(tc, arm->body, value ? &bex : NULL));
        tc_scope_pop(tc);
        free(binds.v.v);

        if (!bt) {
            bt = ty_err(tc->tctx);
            arm->body->ty = bt;
        }
        /* A diverging arm imposes no type on the other arm (Q149). */
        if (expr_diverges(tc, arm->body)) {
            if (value && !has_err(bt))
                bex.ty = bt;
            continue;
        }
        all_diverge = false;
        if (value) {
            if (!have) {
                res = bt;
                have = true;
            } else if (!has_err(res)) {
                res = join(tc, res, bt, arm->body->pos);
            }
            if (!has_err(bt))
                bex.ty = bt;
        }
    }

    if (!res)
        res = ty_err(tc->tctx);
    if (all_diverge)
        res = (ex && ex->ty && !has_err(ex->ty)) ? ex->ty
                                                  : ty_prim(tc->tctx, P_VOID);
    else if (value && ex && ex->ty && !has_err(res))
        res = join(tc, res, ex->ty, m->pos);
    m->ty = res;
    return res;
}

/* On an error path the other operand still needs a type: an untyped reachable
   expression makes hir_verify_core abort instead of reporting the diagnostic. */
static void type_other(Tc *tc, HirExpr *e, bool is_else) {
    HirExpr *o = is_else ? e->c : e->b;

    if (o)
        (void)check_expr(tc, o, NULL);
}

static const Type *check_or_expr(Tc *tc, HirExpr *e, const Expect *ex,
                                 bool is_else) {
    const HirDef *en = NULL;
    const Type *op, *t;
    HirPat *binder = NULL;
    HirExpr *scrut, *handler, *fallback;
    HirPat *pat_ok, *pat_bad;
    HirExpr *body_ok, *body_bad;
    HirDef *bind;
    HirArm *arms;
    Expect sx = { NULL, CX_EXCL };
    uint32_t sidx, eidx;
    int k;

    if (!tc || !e)
        return NULL;
    if (!e->a) {
        type_other(tc, e, is_else);
        return fail(tc, e, E_300, is_else ? "'or else' has no operand"
                                           : "'or' has no operand");
    }

    scrut = e->a;
    op = ty_prune(check_expr(tc, scrut, &sx));
    if (!op || has_err(op)) {
        type_other(tc, e, is_else);
        e->ty = op ? op : ty_err(tc->tctx);
        return e->ty;
    }
    mark_read_use(tc, scrut);

    k = enum_kind(tc, op, &en);
    if (!k) {
        char os[192];

        type_other(tc, e, is_else);
        ty_str_buf(tc->tctx, op, os, sizeof os);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300,
                      "operator '%s' requires an Option or Result operand, found '%s'",
                      is_else ? "or else" : "or", os);
    }

    /* Option: None = 0, Some = 1.  Result: Ok = 0, Err = 1. */
    sidx = (k == OR_OPTION) ? 1 : 0;
    eidx = (k == OR_OPTION) ? 0 : 1;
    ensure_payloads(tc, en);
    t = variant_payload(tc, op, sidx);
    if (!t)
        t = ty_prim(tc->tctx, P_VOID);

    /* Success arm: Some(v) / Ok(v) with v read, or an empty void block. */
    if (is_void(t)) {
        pat_ok = variant_pat(tc, e->pos, op, variant_at(en, sidx), NULL);
        body_ok = empty_void_block(tc, e->pos);
    } else {
        bind = mk_local(tc, e->pos, t);
        pat_ok = variant_pat(tc, e->pos, op, variant_at(en, sidx),
                             mk_pat(tc, e->pos, HP_BIND, t, bind));
        body_ok = local_read(tc, bind, e->pos);
    }

    if (is_else) {
        binder = (HirPat *)e->ext;
        handler = e->c;
        if (!handler || handler->kind != HX_BLOCK || !handler->block)
            return fail(tc, e, E_300, "'or else' has no handler block");
        if (k == OR_OPTION) {
            if (binder && binder->kind == HP_BIND)
                (void)tc_err(tc, binder->pos, E_300,
                             "'or else' on an Option takes no binder");
            pat_bad = variant_pat(tc, e->pos, op, variant_at(en, eidx), NULL);
        } else {
            const Type *f = variant_payload(tc, op, eidx);

            if (!binder)
                binder = mk_pat(tc, e->pos, HP_WILD, f, NULL);
            else if (!f)
                binder = mk_pat(tc, binder->pos, HP_WILD, NULL, NULL);
            pat_bad = variant_pat(tc, e->pos, op, variant_at(en, eidx), binder);
        }
        body_bad = handler;
    } else {
        fallback = e->b;
        if (!fallback)
            return fail(tc, e, E_300, "'or' has no fallback");
        if (k == OR_OPTION) {
            pat_bad = variant_pat(tc, e->pos, op, variant_at(en, eidx), NULL);
        } else {
            const Type *f = variant_payload(tc, op, eidx);
            HirPat *w = f ? mk_pat(tc, e->pos, HP_WILD, f, NULL) : NULL;

            pat_bad = variant_pat(tc, e->pos, op, variant_at(en, eidx), w);
        }
        body_bad = fallback;
    }

    arms = arena_alloc(tyctx_arena(tc->tctx), 2 * sizeof *arms);
    arms[0] = *hir_arm_new(tc->sema, pat_ok, NULL, body_ok, NULL, e->pos);
    arms[1] = *hir_arm_new(tc->sema, pat_bad, NULL, body_bad, NULL,
                           e->pos);

    /* Rewrite the sugar node in place to the match of the plan. */
    e->kind = HX_MATCH;
    e->a = scrut;
    e->b = NULL;
    e->c = NULL;
    e->arms = arms;
    e->narms = 2;
    e->ext = NULL;
    return type_arms(tc, e, ex);
}

const Type *check_or(Tc *tc, HirExpr *e, const Expect *ex) {
    return check_or_expr(tc, e, ex, false);
}

const Type *check_or_else(Tc *tc, HirExpr *e, const Expect *ex) {
    return check_or_expr(tc, e, ex, true);
}
