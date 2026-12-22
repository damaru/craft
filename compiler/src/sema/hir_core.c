#include "sema/hir_core.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/diag_int.h"
#include "base/codes.h"
#include "sema/sema.h"

/* Core HIR builders (the only producers of the HK_* nodes), the zonk pass
   that makes every node type ground after inference, and the verifier that
   asserts the post-condition of the typer (Requirement 37). */

static bool is_core_kind(uint32_t k) {
    return k >= HK_COERCE && k <= HK_CLOSURE_CORE;
}

const HirCore *hir_core(const HirExpr *e) {
    return e && is_core_kind(e->kind) ? e->ext : NULL;
}

HirCore *hir_core_mut(HirExpr *e) {
    return e && is_core_kind(e->kind) ? e->ext : NULL;
}

UseMode hir_use_mode(const HirExpr *e) {
    uint32_t f = e ? e->flags2 : 0;

    if ((f & F2_USE_MASK) == F2_USE_COPY)
        return UM_COPY;
    if ((f & F2_USE_MASK) == F2_USE_MOVE)
        return UM_MOVE;
    return UM_NONE;
}

/* ---- builders ---- */

static HirCore *core_new(Sema *s, HirExpr *e) {
    HirCore *c = arena_alloc(s->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = e->kind;
    e->ext = c;
    return c;
}

HirExpr *hir_mk_match(Sema *s, Pos pos, HirExpr *scrut,
                      HirArm *arms, uint32_t narms, const Type *ty) {
    HirExpr *e = hexpr_new(s, HX_MATCH, pos);

    e->a = scrut;
    e->ty = ty;
    if (narms) {
        e->arms = arena_alloc(s->arena, narms * sizeof *e->arms);
        memcpy(e->arms, arms, narms * sizeof *e->arms);
        e->narms = narms;
    }
    return e;
}

HirExpr *hir_mk_reqcall(Sema *s, Pos pos, const void *req, Sym op,
                        HirTys tyargs, HirExprs args, uint32_t flags) {
    HirExpr *e = hexpr_new(s, (HirExprKind)HK_REQCALL, pos);
    HirCore *c = core_new(s, e);

    c->u.reqcall.req = req;
    c->u.reqcall.op = op;
    c->u.reqcall.tyargs = tyargs;
    c->u.reqcall.args = args;
    c->u.reqcall.flags = flags;
    return e;
}

HirExpr *hir_mk_coerce(Sema *s, Pos pos, CoKind kind, HirExpr *operand) {
    HirExpr *e = hexpr_new(s, (HirExprKind)HK_COERCE, pos);
    HirCore *c = core_new(s, e);

    c->u.coerce.co_kind = kind;
    c->u.coerce.operand = operand;
    e->a = operand;
    return e;
}

HirExpr *hir_mk_borrow(Sema *s, Pos pos, bool excl, HirExpr *place,
                       bool temp, BorrowOrigin origin) {
    HirExpr *e = hexpr_new(s, (HirExprKind)HK_BORROW_CORE, pos);
    HirCore *c = core_new(s, e);

    c->u.borrow.excl = excl;
    c->u.borrow.temp = temp;
    c->u.borrow.origin = origin;
    e->a = place;
    return e;
}

HirExpr *hir_mk_local_fresh(Sema *s, Pos pos, HirDef *local, const Type *ty) {
    HirExpr *e = hexpr_new(s, HX_LOCAL, pos);

    e->def = local;
    e->name = local ? local->name : 0;
    e->ty = ty;
    return e;
}

/* A `break LABEL` in expression position: a block whose single statement is
   the break, typed with the arm's expected type (the loop desugaring of
   §8.5). No HIR expression kind exists for a bare jump. */
HirExpr *hir_mk_loop_break(Sema *s, Pos pos, HirDef *label, const Type *ty) {
    HirExpr *e = hexpr_new(s, HX_BLOCK, pos);
    HirBlock *b = arena_alloc(s->arena, sizeof *b);
    HirStmt *st = arena_alloc(s->arena, sizeof *st);

    memset(b, 0, sizeof *b);
    memset(st, 0, sizeof *st);
    st->kind = HS_BREAK;
    st->pos = pos;
    st->def = label;
    b->pos = pos;
    b->stmts.v = arena_alloc(s->arena, sizeof *b->stmts.v);
    b->stmts.v[0] = st;
    b->stmts.n = 1;
    e->block = b;
    e->ty = ty;
    return e;
}

/* ---- zonk and verify walk ---- */

typedef struct Visit {
    TyCtx *tc;              /* non-NULL: zonk every type in place */
    const Diags *d;         /* non-NULL: verify the checked body */
    const TyVar **seen;     /* verify pass: scheme variables already reported */
    uint32_t nseen, cseen;
} Visit;

static void walk_expr(Visit *v, HirExpr *e);
static void walk_hty(Visit *v, HirTy *t);

static void ice(const Diags *d, Pos at, const char *fmt, ...) {
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);

    if (d && d->m) {
        LineCol lc = srcmap_linecol(d->m, at);

        fprintf(stderr, "%s:%u:%u: internal error [E399]: %s\n",
                srcmap_path(d->m, at.file), (unsigned)lc.line, (unsigned)lc.col, buf);
    } else {
        fprintf(stderr, "internal error [E399] at file %u offset %u: %s\n",
                (unsigned)at.file, (unsigned)at.off, buf);
    }
    abort();
}

static void walk_def_ty(Visit *v, HirDef *d) {
    if (d && v->tc)
        d->ty = ty_zonk(v->tc, d->ty);
}

static void walk_hty(Visit *v, HirTy *t) {
    if (!t)
        return;
    if (v->tc)
        t->ty = ty_zonk(v->tc, t->ty);
    walk_expr(v, t->len);
    walk_expr(v, t->expr);
    for (uint32_t i = 0; i < t->args.n; i++)
        walk_hty(v, t->args.v[i]);
    if (!(t->args.n == 1 && t->args.v[0] == t->inner))
        walk_hty(v, t->inner);
    walk_hty(v, t->inner2);
}

static void walk_pat(Visit *v, HirPat *p) {
    if (!p)
        return;
    if (v->tc) {
        p->ty = ty_zonk(v->tc, p->ty);
        walk_def_ty(v, p->def);
    }
    walk_expr(v, p->lit);
    walk_expr(v, p->lit2);
    for (uint32_t i = 0; i < p->n; i++)
        walk_pat(v, p->kids[i]);
}

static void walk_block(Visit *v, HirBlock *b);
static void walk_stmt(Visit *v, HirStmt *st);
static void walk_item(Visit *v, HirDef *d);

static void walk_scope_locals(Visit *v, HirScope *sc) {
    if (!v->tc || !sc)
        return;
    for (uint32_t i = 0; i < sc->n; i++)
        walk_def_ty(v, sc->v[i]);
}

static void walk_core(Visit *v, HirExpr *e) {
    const HirCore *c;

    if (!is_core_kind(e->kind))
        return;
    c = e->ext;
    if (!c) {
        if (v->d)
            ice(v->d, e->pos, "core HIR node kind %u has no payload", (unsigned)e->kind);
        return;
    }
    switch (e->kind) {
    case HK_COERCE:
        walk_expr(v, c->u.coerce.operand);
        break;
    case HK_REQCALL:
        for (uint32_t i = 0; i < c->u.reqcall.tyargs.n; i++)
            walk_hty(v, c->u.reqcall.tyargs.v[i]);
        for (uint32_t i = 0; i < c->u.reqcall.args.n; i++)
            walk_expr(v, c->u.reqcall.args.v[i]);
        break;
    case HK_INDEX_BI:
        walk_expr(v, c->u.index.key);
        break;
    case HK_VIEW:
        walk_expr(v, c->u.view.lo);
        walk_expr(v, c->u.view.hi);
        break;
    default:
        break;
    }
}


/* Requirement 37: after typing, every reachable expression must have a ground
   type and no surface sugar may survive. `HS_FOR` is exempt (documented in
   docs/lowering.md): its iterator rewrite belongs to the borrow checker's SIR builder. */

/* Kinds typeck must not leave behind. Two documented exceptions are deliberately
   NOT listed (docs/lowering.md, typeck review): a primitive comparison stays
   `HX_BINARY` because `cmp.c` only rewrites requirement-typed comparisons, a
   builtin reached through a member callee (`E.from_int`) keeps its call shape
   because it is not a method dispatch, and an `HX_INDEX` place is reused by the
   borrow and compound-assignment paths instead of being rewritten. */
static bool sugar_expr_kind(uint32_t k) {
    return k == HX_OR || k == HX_ORELSE || k == HX_TRY || k == HX_SLICEOP;
}


/* Every free inference variable still in a type after inference. `found`
   says one was seen, `other` that one of them is not a signature scheme
   variable (a bug the internal-error path still owns). */
static void free_vars(const Type *t, bool *found, bool *other) {
    t = ty_prune(t);
    if (!t)
        return;
    if (t->kind == TY_VAR) {
        if (t->var && !t->var->bound) {
            *found = true;
            if (!t->var->scheme)
                *other = true;
        }
        return;
    }
    if (!(t->flags & TF_HAS_VAR))
        return;
    free_vars(t->elem, found, other);
    for (uint32_t i = 0; t->kids && i < t->n; i++)
        free_vars(t->kids[i], found, other);
}

/* A generalized scheme variable still free in an expression type is a
   signature hole or omitted type the body never solved (sig.c's
   prep_holes/mk_scheme create these, deliberately outside Infer's
   report_vars). It is a hole the programmer must annotate, not an internal
   error: report E311 at the variable's origin, once per variable. */
static void report_scheme_vars(Visit *v, const Type *t, Pos at) {
    const TyVar *tv;
    Pos p;
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return;
    if (t->kind == TY_VAR) {
        if (!t->var || t->var->bound || !t->var->scheme)
            return;
        tv = t->var;
        for (i = 0; i < v->nseen; i++)
            if (v->seen[i] == tv)
                return;
        if (v->nseen == v->cseen) {
            v->cseen = v->cseen ? v->cseen * 2 : 8;
            v->seen = xrealloc(v->seen, v->cseen * sizeof *v->seen);
        }
        v->seen[v->nseen++] = tv;
        p = (tv->origin.file || tv->origin.off) ? tv->origin : at;
        if (v->d)
            diag_add((Diags *)(void *)v->d, SEV_ERROR, E_311, p,
                     "type cannot be inferred; add a type annotation");
        return;
    }
    if (!(t->flags & TF_HAS_VAR))
        return;
    report_scheme_vars(v, t->elem, at);
    for (i = 0; t->kids && i < t->n; i++)
        report_scheme_vars(v, t->kids[i], at);
}

static void verify_expr(Visit *v, HirExpr *e) {
    bool found = false, other = false;

    if (sugar_expr_kind(e->kind)) {
        ice(v->d, e->pos, "surface sugar kind %u survived typing", (unsigned)e->kind);
        return;
    }
    /* Inference completeness: no dangling inference variable may survive.
       TF_HAS_PARAM is not checked here: a generic declaration legitimately
       mentions its parameters, and a use-site leak is tracked separately. */
    if (e->ty && e->kind != HX_ERR && e->ty->kind != TY_ERR &&
        (e->ty->flags & TF_HAS_VAR)) {
        free_vars(e->ty, &found, &other);
        if (found && !other)
            report_scheme_vars(v, e->ty, e->pos);
        else
            ice(v->d, e->pos, "expression kind %u has a non-ground type (flags %u)",
                (unsigned)e->kind, (unsigned)e->ty->flags);
    }
}

static void walk_expr(Visit *v, HirExpr *e) {
    if (!e)
        return;
    if (v->tc) {
        e->ty = ty_zonk(v->tc, e->ty);
        walk_def_ty(v, e->def);
    } else if (!e->ty) {
        ice(v->d, e->pos, "reachable expression kind %u has no type", (unsigned)e->kind);
    } else {
        verify_expr(v, e);
    }

    if (e->kind != HX_DEF && e->kind != HX_QUAL && e->kind != HX_LOCAL &&
        e->kind != HX_TYPE && e->kind != HX_ERR)
        walk_expr(v, e->a);
    walk_expr(v, e->b);
    walk_expr(v, e->c);
    for (uint32_t i = 0; i < e->list.n; i++)
        walk_expr(v, e->list.v[i]);
    walk_block(v, e->block);
    for (uint32_t i = 0; i < e->narms; i++) {
        walk_pat(v, e->arms[i].pat);
        walk_expr(v, e->arms[i].guard);
        walk_expr(v, e->arms[i].body);
    }
    walk_hty(v, e->tyarg);
    for (uint32_t i = 0; i < e->tyargs.n; i++)
        walk_hty(v, e->tyargs.v[i]);
    for (uint32_t i = 0; i < e->params.n; i++) {
        walk_def_ty(v, e->params.v[i]);
        if (e->params.v[i] && e->params.v[i]->kind == DK_PARAM)
            walk_hty(v, e->params.v[i]->as.local.ty);
    }
    walk_hty(v, e->ret);
    if (v->tc)
        for (uint32_t i = 0; i < e->ncaps; i++)
            walk_def_ty(v, e->caps[i].var);
    walk_core(v, e);
}

static void walk_stmt(Visit *v, HirStmt *st) {
    if (!st)
        return;
    walk_hty(v, st->ty);
    walk_expr(v, st->e);
    /* A C-style `for` keeps its init as a HirStmt in st->init; every other
       statement keeps an expression there. Walking it as an expression
       aborted the verifier on `kind 1 has no type`. */
    if (st->kind == HS_FOR)
        // handled below, once walk_stmt is available recursively
        ;
    else
        walk_expr(v, st->init);
    walk_pat(v, st->pat);
    walk_block(v, st->then);
    walk_block(v, st->els);
    if (st->kind == HS_FOR && st->init)
        walk_stmt(v, (HirStmt *)st->init);
    if (st->kind == HS_ITEM)
        walk_item(v, st->def);
    if (st->kids)
        for (uint32_t i = 0; i < st->kids->n; i++)
            walk_stmt(v, st->kids->v[i]);
}

static void walk_block(Visit *v, HirBlock *b) {
    if (!b)
        return;
    walk_scope_locals(v, b->scope);
    for (uint32_t i = 0; i < b->stmts.n; i++)
        walk_stmt(v, b->stmts.v[i]);
    walk_expr(v, b->tail);
}

static void walk_item(Visit *v, HirDef *d) {
    if (!d)
        return;
    walk_def_ty(v, d);
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:
        for (uint32_t i = 0; i < d->as.agg.fields.n; i++)
            walk_item(v, d->as.agg.fields.v[i]);
        break;
    case DK_ENUM:
        for (uint32_t i = 0; i < d->as.en.variants.n; i++)
            walk_item(v, d->as.en.variants.v[i]);
        walk_hty(v, d->as.en.underlying);
        break;
    case DK_VARIANT:
        for (uint32_t i = 0; i < d->as.variant.payload.n; i++)
            walk_hty(v, d->as.variant.payload.v[i]);
        walk_expr(v, d->as.variant.value);
        break;
    case DK_FIELD:
        walk_hty(v, d->as.field.ty);
        break;
    case DK_FN:
        for (uint32_t i = 0; i < d->as.fn.params.n; i++)
            walk_item(v, d->as.fn.params.v[i]);
        walk_hty(v, d->as.fn.ret);
        walk_block(v, d->as.fn.body);
        break;
    case DK_CTFN:
        for (uint32_t i = 0; i < d->as.fn.params.n; i++)
            walk_item(v, d->as.fn.params.v[i]);
        walk_hty(v, d->as.fn.ret);
        break;                      /* CT body: typed by the CT evaluator, not typeck */
    case DK_METHOD:
    case DK_FOREIGN_FN:
        for (uint32_t i = 0; i < d->as.fn.params.n; i++)
            walk_item(v, d->as.fn.params.v[i]);
        walk_hty(v, d->as.fn.ret);
        walk_block(v, d->as.fn.body);
        break;
    case DK_CONST:
    case DK_VAR:
        walk_hty(v, d->as.cnst.ty);
        if (!d->as.cnst.cval)
            walk_expr(v, d->as.cnst.init);
        break;
    case DK_ALIAS:
        walk_hty(v, d->as.alias.target);
        break;
    case DK_LOCAL:
    case DK_PARAM:
        walk_hty(v, d->as.local.ty);
        break;
    default:
        break;
    }
}

void hir_zonk(TyCtx *tc, struct HirUnit *u) {
    Visit v = { tc, NULL, NULL, 0, 0 };

    if (!tc || !u)
        return;
    for (uint32_t i = 0; i < u->items.n; i++)
        walk_item(&v, u->items.v[i]);
    for (uint32_t i = 0; i < u->hidden.n; i++)
        walk_item(&v, u->hidden.v[i]);
}

/* The verifier is a post-condition of a *successful* typing run: a program that
   already has errors is allowed to leave partial nodes behind, so the sugar and
   groundness checks are skipped and only the real diagnostics are reported. */
static bool diags_have_error(const Diags *d) {
    if (!d)
        return false;
    for (size_t i = 0; i < d->n; i++)
        if (d->v[i].sev == SEV_ERROR)
            return true;
    return false;
}

void hir_verify_core(struct HirUnit *u, const Diags *d) {
    Visit v = { NULL, d, NULL, 0, 0 };

    if (!u || diags_have_error(d))
        return;
    for (uint32_t i = 0; i < u->items.n; i++)
        walk_item(&v, u->items.v[i]);
    for (uint32_t i = 0; i < u->hidden.n; i++)
        walk_item(&v, u->hidden.v[i]);
    free(v.seen);
}
