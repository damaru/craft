/* Closure literals: capture lowering and child bodies (M5d d10;
 * spec/language.md §7.6, §9.5, Q84, Q107, Q123; spec/borrow-checker.md
 * §10.6; compiler/docs/sir.md "Closures").
 *
 * One closure literal lowers to an `RV_CLOSURE` rvalue plus a child
 * `SirBody` appended to the enclosing body's `SirBody.closures`:
 *
 *   - the closure kind comes from the literal's type through the TyView
 *     (`ref`/`mut`/`own`/`gc` of a function type, or a plain `STK_FN` for a
 *     capture-free literal);
 *   - `bld_capture_analyze` (build_capture.c) gives the captures in the
 *     final mode of that kind (shared borrow, exclusive borrow, copy or
 *     move) in a deterministic order;
 *   - every borrow capture is lowered first to an explicit `RV_REF` into a
 *     fresh temporary of the current temp scope, one `LV_CAPTURE` loan per
 *     capture (shared or exclusive as the mode says, never two-phase), so
 *     facts and conflict checks see a Mut loan per exclusive capture
 *     (spec/rules.md C.3a rule 2);
 *   - `RV_CLOSURE` then takes those temporaries and the by-value captures
 *     as operands, in the same order; a by-value capture operand is a read
 *     (copy or move by `Copy`) of the captured place, so a moved capture is
 *     `Moved` in the enclosing body after the literal;
 *   - the destination is `*dst` or, when the value is discarded, a fresh
 *     temporary of the current statement's temp scope (the closure value is
 *     dropped there when its type needs a drop).
 *
 * Child body layout:
 *
 *   _0            return slot (LF_RET), typed by the closure result
 *   _1 .. _nargs  closure value parameters (LF_ARG), in declaration order
 *   upvars        one local per capture, in `RV_CLOSURE` operand order,
 *                 flagged LF_UPVAR and typed by its capture mode:
 *                   HCAP_REF  -> ref(_, V)   (and the body derefs it)
 *                   HCAP_MUT  -> mut(_, V)   (and the body derefs it)
 *                   HCAP_COPY -> V
 *                   HCAP_MOVE -> V
 *   rest          locals and temporaries created while lowering the body
 *
 * V is the type of the captured outer variable as the body's HIR sees it.
 * The upvar locals are created through the arena of the child body and
 * never registered as owners: the environment owns a by-value capture (the
 * closure value's drop, or the defining frame for a stack closure's
 * environment), not a single invocation of the body.  They are live for the
 * whole body and get their STORAGE_LIVE/STORAGE_DEAD from the BS_FN scope.
 *
 * References in the child body: the body's HIR names the outer variable
 * with its declared type V, while the upvar local for a borrow capture has
 * the capture type ref(_, V) / mut(_, V).  Before lowering the body this
 * file copies the body's HIR and wraps every reference to such an upvar in
 * a built-in dereference node (`HK_DEREF_BI`, type V), so the child SIR
 * reaches the variable through the captured borrow (`*upvar`): a write in a
 * shared closure stays a write through `ref` and is E003, and a `mut`
 * upvar keeps its exclusive view semantics.  Nested closure literals are
 * left untouched in the copied tree; each nested literal transforms its own
 * body when it is lowered, and the capture analysis of the nested literal
 * already sees the original defs.
 *
 * Type shapes: borrow captures use `ref(_, V)` / `mut(_, V)` uniformly
 * ("typed by capture mode"); the Q122 reborrow/deref-borrow shapes of
 * capturing an `own`/`gc`/`mut`/`ref` variable are a known gap reported
 * with this task (the HIR of the closure body still refers to the variable
 * with its declared type, so a shape change would need a capture record or
 * a rewritten HIR).
 *
 * The child body's signature is built here from the closure's function
 * type (parameters, result, recv none).  Region slots are not filled in:
 * M5c's slot computation owns them and takes the signature of a named
 * declaration, which a closure literal is not. */

#include <stdint.h>
#include <string.h>

#include "build_capture.h"

#include "check/check.h"
#include "check/sig.h"
#include "sema/hir_core.h"
#include "sema/types.h"
#include "syntax/ast.h"

/* ---- upvar table of the body currently being lowered ------------------ */

typedef struct ClUpvar {
    const HirDef *def;              /* outer variable captured */
    SirLocal local;                 /* child local id */
    SirTy ty;                       /* local type: ref/mut(V) or V */
    SirTy val_ty;                   /* V: the variable's type in the body */
    uint8_t mode;                   /* HCAP_* */
    uint8_t borrow;                 /* HCAP_REF or HCAP_MUT: accesses deref */
    uint8_t ptr_kind;               /* TY_REF / TY_MUT for the synthetic deref */
} ClUpvar;

/* A frame is pushed on the C stack while one closure child body is being
 * lowered; nested closure literals push their own frames above it.  Capture
 * lowering for a nested literal looks the captured variable up here to know
 * whether it is a by-value upvar or a borrow upvar of the current body. */
typedef struct ClFrame {
    const SirBody *body;
    const ClUpvar *up;
    uint32_t n;
    struct ClFrame *prev;
} ClFrame;

static ClFrame *cl_frames;

static const ClUpvar *cl_lookup(const SirBody *body, const HirDef *def) {
    const ClFrame *f;

    if (!def)
        return NULL;
    for (f = cl_frames; f; f = f->prev) {
        uint32_t i;

        if (f->body != body)
            continue;
        for (i = 0; i < f->n; i++)
            if (f->up[i].def == def)
                return &f->up[i];
    }
    return NULL;
}

/* ---- small helpers --------------------------------------------------- */

static SirTy bcl_var_ty(const HirDef *d) {
    if (!d)
        return NULL;
    if (d->ty)
        return d->ty;
    if (d->as.local.ty)
        return d->as.local.ty->ty;
    return NULL;
}

static bool bcl_is_copy(const Bld *b, SirTy t) {
    if (!b || !b->tv || !b->tv->is_copy || !t)
        return false;
    return b->tv->is_copy(b->tv->cx, t);
}

static Arena *bcl_body_arena(const Bld *b) {
    if (b && b->body && b->body->arena)
        return b->body->arena;
    return b ? b->a : NULL;
}

static const TyView *bcl_tv(const Bld *b) {
    return b ? b->tv : NULL;
}

static SirTy bcl_borrow_ty(Bld *b, bool excl, SirTy inner) {
    TyCtx *tc = (b && b->cx) ? b->cx->tc : NULL;
    const Type *t = (const Type *)inner;

    if (!tc || !t)
        return inner;               /* no type context: keep the SIR valid */
    return (SirTy)(excl ? ty_mut(tc, region_elided(tc), t)
                        : ty_ref(tc, region_elided(tc), t));
}

static bool bcl_is_void(const Bld *b, SirTy ty) {
    const TyView *tv = bcl_tv(b);

    if (!ty)
        return true;
    if (!tv || !tv->kind)
        return false;
    return tv->kind(tv->cx, ty) == STK_VOID;
}

/* The function type behind a closure literal: the literal's own type for a
 * plain function value, or the pointee of ref/mut/own/gc for a closure. */
static SirTy bcl_fn_ty(const Bld *b, const HirExpr *e) {
    const TyView *tv = bcl_tv(b);
    SirTyKind k;

    if (!e || !e->ty || !tv || !tv->kind)
        return NULL;
    k = tv->kind(tv->cx, e->ty);
    if (k == STK_FN)
        return e->ty;
    if ((k == STK_CLOSURE_REF || k == STK_CLOSURE_MUT ||
         k == STK_CLOSURE_OWN || k == STK_CLOSURE_GC) && tv->arg)
        return tv->arg(tv->cx, e->ty, 0);
    return NULL;
}

/* Parameters and result of the closure from its function type; falls back
 * to the written parameter declarations when no function type is visible. */
static void bcl_fn_parts(const Bld *b, const HirExpr *e, SirTy *ret_out,
                         const TyView **tv_out, SirTy *fn_out,
                         uint32_t *nfn_out) {
    const TyView *tv = bcl_tv(b);
    SirTy fn = bcl_fn_ty(b, e);
    uint32_t nfn = 0;
    SirTy ret = NULL;

    if (tv_out)
        *tv_out = tv;
    if (fn_out)
        *fn_out = fn;
    if (fn && tv && tv->kind && tv->kind(tv->cx, fn) == STK_FN && tv->nargs) {
        uint32_t na = tv->nargs(tv->cx, fn);

        if (na >= 1) {
            nfn = na - 1;
            if (tv->arg)
                ret = tv->arg(tv->cx, fn, na - 1);
        }
    }
    if (!ret && e && e->ret)
        ret = e->ret->ty;
    if (ret_out)
        *ret_out = ret;
    if (nfn_out)
        *nfn_out = nfn;
}

static SirTy bcl_param_ty(const Bld *b, const HirExpr *e, uint32_t pidx,
                          const HirDef *p, uint32_t nfn) {
    const TyView *tv = bcl_tv(b);
    SirTy fn = bcl_fn_ty(b, e);

    if (fn && pidx < nfn && tv && tv->arg)
        return tv->arg(tv->cx, fn, pidx);
    if (p) {
        if (p->ty)
            return p->ty;
        if (p->as.local.ty)
            return p->as.local.ty->ty;
    }
    return NULL;
}

/* ---- HIR transformation: deref borrow upvars ------------------------- */

typedef struct ClXform {
    Arena *a;
    const ClUpvar *up;
    uint32_t n;
} ClXform;

static HirExpr *xf_expr(ClXform *x, const HirExpr *e);

static const ClUpvar *xf_find(const ClXform *x, const HirDef *def) {
    uint32_t i;

    if (!x || !def)
        return NULL;
    for (i = 0; i < x->n; i++)
        if (x->up[i].def == def)
            return &x->up[i];
    return NULL;
}

/* Replace one reference to a borrow-captured variable with `*upvar`: an
 * `HX_LOCAL` of the upvar's ref/mut type wrapped in `HK_DEREF_BI` of the
 * reference's declared type. */
static HirExpr *xf_local_deref(ClXform *x, const HirExpr *e,
                               const ClUpvar *u) {
    Arena *a = x->a;
    HirExpr *lv = (HirExpr *)arena_alloc(a, sizeof *lv);
    HirExpr *d = (HirExpr *)arena_alloc(a, sizeof *d);
    HirCore *c = (HirCore *)arena_alloc(a, sizeof *c);

    memset(lv, 0, sizeof *lv);
    memset(d, 0, sizeof *d);
    memset(c, 0, sizeof *c);
    lv->kind = (uint32_t)HX_LOCAL;
    lv->pos = e->pos;
    lv->hyg = e->hyg;
    lv->ast = e->ast;
    lv->def = e->def;
    lv->name = e->def ? e->def->name : e->name;
    lv->ty = u->ty;
    c->kind = (uint32_t)HK_DEREF_BI;
    c->u.deref.kind = (TyKind)u->ptr_kind;
    d->kind = (uint32_t)HK_DEREF_BI;
    d->pos = e->pos;
    d->hyg = e->hyg;
    d->ast = e->ast;
    d->ty = e->ty ? e->ty : u->val_ty;
    d->a = lv;
    d->ext = c;
    d->flags2 = e->flags2 & (uint32_t)(F2_USE_COPY | F2_USE_MOVE);
    return d;
}

static HirPat *xf_pat(ClXform *x, const HirPat *p) {
    HirPat *n;
    uint32_t i;

    if (!p)
        return NULL;
    n = (HirPat *)arena_alloc(x->a, sizeof *n);
    *n = *p;
    n->lit = xf_expr(x, p->lit);
    n->lit2 = xf_expr(x, p->lit2);
    if (p->n && p->kids) {
        HirPat **kids = (HirPat **)arena_alloc(x->a, (size_t)p->n * sizeof *kids);

        for (i = 0; i < p->n; i++)
            kids[i] = xf_pat(x, p->kids[i]);
        n->kids = kids;
    }
    return n;
}

static HirStmt *xf_stmt(ClXform *x, const HirStmt *st);
static HirBlock *xf_block(ClXform *x, const HirBlock *blk);

static HirExpr *xf_core(ClXform *x, const HirExpr *e) {
    const HirCore *c = hir_core(e);
    HirCore *nc;

    if (!c)
        return (HirExpr *)e->ext;
    nc = (HirCore *)arena_alloc(x->a, sizeof *nc);
    *nc = *c;
    switch (e->kind) {
    case HK_COERCE:
        nc->u.coerce.operand = xf_expr(x, c->u.coerce.operand);
        break;
    case HK_REQCALL:
        if (c->u.reqcall.args.n && c->u.reqcall.args.v) {
            HirExpr **av = (HirExpr **)arena_alloc(
                x->a, (size_t)c->u.reqcall.args.n * sizeof *av);
            uint32_t i;

            for (i = 0; i < c->u.reqcall.args.n; i++)
                av[i] = xf_expr(x, c->u.reqcall.args.v[i]);
            nc->u.reqcall.args.v = av;
        }
        break;
    case HK_INDEX_BI:
        nc->u.index.key = xf_expr(x, c->u.index.key);
        break;
    case HK_VIEW:
        nc->u.view.lo = xf_expr(x, c->u.view.lo);
        nc->u.view.hi = xf_expr(x, c->u.view.hi);
        break;
    default:
        break;
    }
    return (HirExpr *)nc;
}

static HirExpr *xf_expr(ClXform *x, const HirExpr *e) {
    HirExpr *n;

    if (!e)
        return NULL;
    /* A reference to a borrow-captured upvar becomes `*upvar`. */
    if (e->kind == HX_LOCAL || e->kind == HX_DEF || e->kind == HX_QUAL) {
        if (e->def && (e->def->kind == DK_LOCAL || e->def->kind == DK_PARAM)) {
            const ClUpvar *u = xf_find(x, e->def);

            if (u && u->borrow)
                return xf_local_deref(x, e, u);
        }
    }
    /* A nested closure literal is lowered by its own bld_closure call; its
     * body must stay in the original HIR so that call transforms it once. */
    if (e->kind == HX_CLOSURE || e->kind == HK_CLOSURE_CORE)
        return (HirExpr *)(uintptr_t)e;

    n = (HirExpr *)arena_alloc(x->a, sizeof *n);
    *n = *e;
    n->a = xf_expr(x, e->a);
    n->b = xf_expr(x, e->b);
    n->c = xf_expr(x, e->c);
    if (e->list.n && e->list.v) {
        HirExpr **v = (HirExpr **)arena_alloc(x->a, (size_t)e->list.n * sizeof *v);
        uint32_t i;

        for (i = 0; i < e->list.n; i++)
            v[i] = xf_expr(x, e->list.v[i]);
        n->list.v = v;
    }
    n->block = xf_block(x, e->block);
    if (e->narms && e->arms) {
        HirArm *arms = (HirArm *)arena_alloc(x->a, (size_t)e->narms * sizeof *arms);
        uint32_t i;

        for (i = 0; i < e->narms; i++) {
            arms[i] = e->arms[i];
            arms[i].pat = xf_pat(x, e->arms[i].pat);
            arms[i].guard = xf_expr(x, e->arms[i].guard);
            arms[i].body = xf_expr(x, e->arms[i].body);
        }
        n->arms = arms;
    }
    n->ext = xf_core(x, e);
    return n;
}

static HirStmt *xf_stmt(ClXform *x, const HirStmt *st) {
    HirStmt *n;

    if (!st)
        return NULL;
    /* A local item has no run-time statements here and its body cannot
     * capture (spec/language.md §9.5); leave the node untouched. */
    if (st->kind == HS_ITEM || st->kind == HS_WHEN_CT)
        return (HirStmt *)(uintptr_t)st;
    n = (HirStmt *)arena_alloc(x->a, sizeof *n);
    *n = *st;
    if (st->kind == HS_FOR) {
        if (st->ast && st->ast->kind == NK_FOR_IN) {
            n->e = xf_expr(x, st->e);
            n->then = xf_block(x, st->then);
            n->init = NULL;
            n->step = NULL;
        } else {
            /* C-style `for`: init and step are HirStmt nodes cast into the
             * init field (see sema/hir_build_stmt.c). */
            n->init = st->init
                ? (HirExpr *)(void *)xf_stmt(x, (const HirStmt *)(const void *)st->init)
                : NULL;
            n->e = xf_expr(x, st->e);
            n->step = xf_stmt(x, st->step);
            n->then = xf_block(x, st->then);
            n->els = xf_block(x, st->els);
        }
        return n;
    }
    n->e = xf_expr(x, st->e);
    n->init = xf_expr(x, st->init);
    n->pat = xf_pat(x, st->pat);
    n->then = xf_block(x, st->then);
    n->els = xf_block(x, st->els);
    if (st->kids) {
        HirStmts *kids = (HirStmts *)arena_alloc(x->a, sizeof *kids);
        uint32_t i;

        kids->n = st->kids->n;
        kids->v = NULL;
        if (kids->n) {
            kids->v = (HirStmt **)arena_alloc(x->a, (size_t)kids->n * sizeof *kids->v);
            for (i = 0; i < kids->n; i++)
                kids->v[i] = xf_stmt(x, st->kids->v[i]);
        }
        n->kids = kids;
    }
    return n;
}

static HirBlock *xf_block(ClXform *x, const HirBlock *blk) {
    HirBlock *n;
    uint32_t i;

    if (!blk)
        return NULL;
    n = (HirBlock *)arena_alloc(x->a, sizeof *n);
    *n = *blk;
    if (blk->stmts.n && blk->stmts.v) {
        HirStmt **v = (HirStmt **)arena_alloc(x->a,
                                              (size_t)blk->stmts.n * sizeof *v);

        for (i = 0; i < blk->stmts.n; i++)
            v[i] = xf_stmt(x, blk->stmts.v[i]);
        n->stmts.v = v;
    }
    n->tail = xf_expr(x, blk->tail);
    return n;
}

/* ---- capture places and operands in the enclosing body ---------------- */

/* The place of the captured variable in the current body.  When the variable
 * is an upvar of the current body (a nested closure capturing it), the
 * current body reaches it through its own upvar local; a borrow upvar is
 * reached through one `PJ_DEREF`, matching the transform of the body's HIR. */
static SirPlace bcl_capture_place(Bld *b, const HirDef *def, BldAccess acc,
                                  SirTy *out_ty) {
    const ClUpvar *u = cl_lookup(b->body, def);
    SirTy ty = bcl_var_ty(def);

    if (u) {
        SirPlace p = sir_place_local(b->body, u->local);

        if (u->borrow) {
            SirProj pr;

            memset(&pr, 0, sizeof pr);
            pr.kind = PJ_DEREF;
            pr.idx = 0;
            pr.key = SIR_NONE;
            pr.ty = u->ty;
            p = sir_place_proj(b->body, p, pr);
            if (out_ty)
                *out_ty = u->val_ty;
        } else if (out_ty) {
            *out_ty = u->ty;
        }
        return p;
    }
    {
        HirExpr lv;
        const void *slot = b->locals ? map_get(b->locals, def) : NULL;

        memset(&lv, 0, sizeof lv);
        lv.kind = (uint32_t)HX_LOCAL;
        lv.def = (HirDef *)def;
        lv.ty = ty;
        lv.pos = def ? def->pos : (Pos){ 0, 0 };
        lv.name = def ? def->name : 0;
        if (slot && !ty) {
            SirLocal l = (SirLocal)((uintptr_t)slot - 1u);

            if (b->body && l < b->body->nlocals)
                lv.ty = b->body->locals[l].ty;
        }
        if (out_ty)
            *out_ty = lv.ty;
        return bld_place(b, &lv, acc);
    }
}

/* One `RV_REF` into a temp for a borrow capture: Shared or Mut loan with
 * flavor `LV_CAPTURE`, never two-phase. */
static SirOperand bcl_ref_capture(Bld *b, const HirExpr *e, const HirCapture *cap,
                                  bool excl, SirTy env_ty) {
    SirOperand o;
    SirTy pty = NULL;
    SirPlace place;
    SirLocal tmp;
    SirOrigin org;

    memset(&o, 0, sizeof o);
    org = bld_origin(b, e);
    place = bcl_capture_place(b, cap->var, excl ? BA_EXCL : BA_SHARED, &pty);
    tmp = bld_temp(b, env_ty, e);
    o.place = sir_place_local(b->body, tmp);
    o.ty = env_ty;
    o.kind = bcl_is_copy(b, env_ty) ? SO_COPY : SO_MOVE;
    if (b->cur != SIR_NONE && tmp != SIR_NONE) {
        SirLoanInfo li;
        SirLoan loan;
        SirRvalue rv;
        SirStmt st;

        memset(&li, 0, sizeof li);
        li.kind = excl ? (uint8_t)SB_MUT : (uint8_t)SB_SHARED;
        li.flavor = (uint8_t)LV_CAPTURE;
        li.two_phase = 0;
        li.place = place;
        li.org = org;
        loan = sir_new_loan(b->body, li);

        memset(&rv, 0, sizeof rv);
        rv.kind = (uint8_t)RV_REF;
        rv.sub = li.kind;
        rv.ty = env_ty;
        rv.place = place;
        rv.loan = loan;

        memset(&st, 0, sizeof st);
        st.kind = (uint8_t)ST_ASSIGN;
        st.org = org;
        st.u.assign.dst = o.place;
        st.u.assign.rv = rv;
        bld_emit(b, st);
    }
    return o;
}

/* A by-value capture operand: a read of the variable's place, copied for a
 * Copy value and moved otherwise (spec/language.md §7.6, Q84). */
static SirOperand bcl_value_capture(Bld *b, const HirCapture *cap) {
    SirOperand o;
    SirTy pty = NULL;
    SirPlace place;

    memset(&o, 0, sizeof o);
    place = bcl_capture_place(b, cap->var, BA_VALUE, &pty);
    if (!pty)
        pty = bcl_var_ty(cap->var);
    o.place = place;
    o.ty = pty;
    o.kind = (cap->mode == HCAP_COPY || bcl_is_copy(b, pty)) ? SO_COPY : SO_MOVE;
    return o;
}

/* ---- child body ------------------------------------------------------ */

static uint32_t bcl_add_child(Bld *b, SirBody *child) {
    SirBody *par = b->body;
    Arena *ar = bcl_body_arena(b);
    uint32_t idx;
    SirBody **arr;

    if (!par || !ar || par->nclosures == UINT32_MAX)
        return SIR_NONE;
    idx = par->nclosures;
    arr = (SirBody **)arena_alloc(ar, ((size_t)idx + 1) * sizeof *arr);
    if (idx && par->closures)
        memcpy(arr, par->closures, (size_t)idx * sizeof *arr);
    arr[idx] = child;
    par->closures = arr;
    par->nclosures = idx + 1;
    return idx;
}

static void bcl_setup_child(Bld *b, SirBody *child, Bld *cb) {
    memset(cb, 0, sizeof *cb);
    cb->a = b->a;
    cb->cx = b->cx;
    cb->body = child;
    cb->tv = b->tv;
    cb->diags = b->diags;
    cb->cur = SIR_NONE;
    cb->next_defer_copy = SIR_NONE;
    cb->locals = map_new_ptr();
    cb->labels = map_new_ptr();
}

/* Build the child body: locals, upvars, transformed body, exit sequence
 * and classification/numbering.  Returns the upvar table in *ups_out and
 * the number of upvars so the caller can keep it alive for nested captures
 * while the child body is lowered. */
static void bcl_build_child(Bld *b, const HirExpr *e, SirBody *child,
                            const HirCapture *caps, uint32_t ncaps,
                            ClUpvar **ups_out) {
    Bld cb;
    Arena *ar = bcl_body_arena(b);
    const TyView *tv = bcl_tv(b);
    SirTy fn_ty = NULL, fn_ret = NULL;
    uint32_t nfn = 0, nargs = 0, i;
    ClUpvar *ups = NULL;
    ClFrame frame;
    const HirBlock *body_h = e->block;
    bool has_borrow = false;
    SirSig *sig;

    bcl_fn_parts(b, e, &fn_ret, &tv, &fn_ty, &nfn);
    bcl_setup_child(b, child, &cb);

    /* Entry block, return slot `_0` and the body's function scope. */
    child->entry = bld_new_block(&cb);
    bld_set_cur(&cb, child->entry);
    {
        SirLocal zero = sir_new_local(child, fn_ret, 0, (uint16_t)LF_RET, e->pos);

        if (zero != SIR_NONE && zero < child->nlocals) {
            child->locals[zero].bind = e->ast ? e->ast->id : SIR_NONE;
            child->locals[zero].scope_kind = (uint8_t)BS_FN;
        }
    }
    bld_scope_push(&cb, BS_FN, SIR_NONE);

    /* Value parameters `_1 .. _nargs`, in declaration order. */
    for (i = 0; i < e->params.n; i++) {
        const HirDef *p = e->params.v[i];
        SirTy pty;
        SirLocal l;

        if (!p || p->kind != DK_PARAM)
            continue;
        pty = bcl_param_ty(b, e, nargs, p, nfn);
        l = bld_local_of(&cb, p);
        if (l == SIR_NONE || l >= child->nlocals) {
            uint16_t flags = (uint16_t)LF_ARG;

            if (p->flags & DF_MUTABLE)
                flags |= (uint16_t)LF_VAR;
            l = sir_new_local(child, pty, p->name, flags, p->pos);
            if (l != SIR_NONE && l < child->nlocals) {
                child->locals[l].bind = p->ast ? p->ast->id : SIR_NONE;
                child->locals[l].scope_kind = (uint8_t)BS_FN;
            }
        } else {
            child->locals[l].ty = pty;
        }
        if (l != SIR_NONE && l < child->nlocals)
            bld_reg_owner(&cb, l);
        nargs++;
    }
    child->nargs = nargs;

    /* Upvar locals, one per capture in RV_CLOSURE operand order.  They are
     * live for the whole body but are not registered as owners: the
     * environment owns a by-value capture, not one call of the body. */
    if (ncaps) {
        ups = (ClUpvar *)arena_alloc(ar, (size_t)ncaps * sizeof *ups);
        memset(ups, 0, (size_t)ncaps * sizeof *ups);
        for (i = 0; i < ncaps; i++) {
            const HirDef *var = caps[i].var;
            const ClUpvar *parent = cl_lookup(b->body, var);
            SirTy vty = parent ? parent->val_ty : bcl_var_ty(var);
            SirTy up_ty;
            uint16_t flags = (uint16_t)LF_UPVAR;
            SirLocal l;
            Pos pos;
            bool borrow = caps[i].mode == HCAP_REF || caps[i].mode == HCAP_MUT;

            if (caps[i].mode == HCAP_REF)
                up_ty = bcl_borrow_ty(b, false, vty);
            else if (caps[i].mode == HCAP_MUT)
                up_ty = bcl_borrow_ty(b, true, vty);
            else
                up_ty = vty;
            /* A by-value upvar of a `var` outer binding is writable in the
             * body; a borrow upvar is an exclusive/shared view and the
             * body reaches the variable through its deref, so it is not a
             * mutable binding of its own. */
            if (!borrow && var && (var->flags & DF_MUTABLE))
                flags |= (uint16_t)LF_VAR;
            pos = var ? var->pos : caps[i].pos;
            l = sir_new_local(child, up_ty, var ? var->name : 0, flags, pos);
            if (l != SIR_NONE && l < child->nlocals) {
                child->locals[l].bind = (var && var->ast) ? var->ast->id : SIR_NONE;
                child->locals[l].scope_kind = (uint8_t)BS_FN;
                if (var)
                    map_put(cb.locals, var, (void *)(uintptr_t)(l + 1u));
            }
            ups[i].def = var;
            ups[i].local = l;
            ups[i].ty = up_ty;
            ups[i].val_ty = vty;
            ups[i].mode = caps[i].mode;
            ups[i].borrow = (uint8_t)borrow;
            ups[i].ptr_kind = (caps[i].mode == HCAP_MUT) ? (uint8_t)TY_MUT
                                                         : (uint8_t)TY_REF;
            if (ups[i].borrow)
                has_borrow = true;
        }
    }

    /* Copied body with borrow-upvar references wrapped in a deref. */
    if (has_borrow && e->block) {
        ClXform xf;

        xf.a = ar;
        xf.up = ups;
        xf.n = ncaps;
        body_h = xf_block(&xf, e->block);
    }

    /* Push the upvar frame while the child body is lowered so nested
     * closure literals can resolve captures of the child body's upvars. */
    frame.body = child;
    frame.up = ups;
    frame.n = ncaps;
    frame.prev = cl_frames;
    cl_frames = &frame;

    {
        SirTy rty = child->nlocals ? child->locals[0].ty : NULL;
        bool ret_void = bcl_is_void(b, rty);
        SirPlace ret_place = sir_place_local(child, 0);

        bld_block(&cb, body_h, ret_void ? NULL : &ret_place);
    }
    while (cb.scopes.n > 0)
        bld_scope_pop(&cb);
    if (cb.cur != SIR_NONE) {
        SirTerm t;

        memset(&t, 0, sizeof t);
        t.kind = (uint8_t)TM_RETURN;
        t.org = bld_origin(&cb, e);
        bld_term(&cb, t);
    }
    cl_frames = frame.prev;

    /* The child's signature: parameters and result of the closure's
     * function type; no receiver and no declared lifetime parameters. */
    sig = (SirSig *)arena_alloc(ar, sizeof *sig);
    memset(sig, 0, sizeof *sig);
    sig->nparam = child->nargs;
    if (child->nargs) {
        SirTy *pv = (SirTy *)arena_alloc(ar,
                                         (size_t)child->nargs * sizeof *pv);

        for (i = 0; i < child->nargs; i++)
            pv[i] = child->locals[1u + i].ty;
        sig->param = pv;
    }
    sig->ret = child->nlocals ? child->locals[0].ty : fn_ret;
    sig->recv = 0;
    sig->diverges = false;
    sig->is_unsafe = false;
    child->sig = sig;

    sir_classify_locals(child);
    (void)sir_number(child);

    map_free(cb.locals);
    map_free(cb.labels);
    vec_free(&cb.scopes);
    *ups_out = ups;
}

/* ---- entry point ----------------------------------------------------- */

void bld_closure(Bld *b, const struct HirExpr *e, SirPlace *dst) {
    Arena *ar;
    HirCapture *caps = NULL;
    uint32_t ncaps = 0, i, idx;
    SirBody *child;
    SirOperand *ops = NULL;
    ClUpvar *ups = NULL;
    SirPlace dest;
    SirRvalue rv;
    SirStmt st;
    if (!b || !b->body || !e)
        return;
    if (b->cur == SIR_NONE)
        return;                         /* unreachable code is not lowered */
    ar = bcl_body_arena(b);
    if (!ar)
        return;

    bld_capture_analyze(b, e, &caps, &ncaps);

    /* Child body and its upvar locals. */
    child = sir_body_new(ar, e->name, SIR_NONE, e->pos, b->tv);
    if (!child)
        return;
    child->flags = (uint32_t)BODY_CLOSURE;
    if (b->body->flags & BODY_GENERIC)
        child->flags |= BODY_GENERIC;
    bcl_build_child(b, e, child, caps, ncaps, &ups);

    /* The RV_CLOSURE operands, in capture order: one REF temp per borrow
     * capture, a copy/move read for each by-value capture. */
    if (ncaps) {
        ops = (SirOperand *)arena_alloc(ar, (size_t)ncaps * sizeof *ops);
        for (i = 0; i < ncaps; i++) {
            if (caps[i].mode == HCAP_REF) {
                SirTy env_ty = ups[i].ty;

                ops[i] = bcl_ref_capture(b, e, &caps[i], false, env_ty);
            } else if (caps[i].mode == HCAP_MUT) {
                SirTy env_ty = ups[i].ty;

                ops[i] = bcl_ref_capture(b, e, &caps[i], true, env_ty);
            } else {
                ops[i] = bcl_value_capture(b, &caps[i]);
            }
        }
    }

    idx = bcl_add_child(b, child);

    /* Destination: *dst, or a temporary of the current temp scope. */
    if (dst) {
        dest = *dst;
    } else {
        SirLocal t = bld_temp(b, e->ty, e);

        if (t == SIR_NONE)
            return;
        dest = sir_place_local(b->body, t);
    }
    memset(&rv, 0, sizeof rv);
    rv.kind = (uint8_t)RV_CLOSURE;
    rv.ty = e->ty;
    rv.n = ncaps;
    rv.ops = ops;
    rv.closure = idx;

    memset(&st, 0, sizeof st);
    st.kind = (uint8_t)ST_ASSIGN;
    st.org = bld_origin(b, e);
    st.u.assign.dst = dest;
    st.u.assign.rv = rv;
    bld_emit(b, st);
}
