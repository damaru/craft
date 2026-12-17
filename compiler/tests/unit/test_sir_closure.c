/* Unit tests for the closure builder (src/sir/build_closure.c) and the
 * closure capture analysis (src/sir/build_capture.c).
 *
 * A hand-built typed HIR (HX_CLOSURE nodes with hand-made params, bodies and
 * capture lists) is lowered through `bld_closure` on a minimal parent
 * builder; the parent and the child bodies are checked with `sir_verify`,
 * and the SIR is inspected for capture operands, REF temps and loans
 * (spec/language.md §7.6, §9.5, Q84; compiler/docs/sir.md "Closures").
 *
 * Types are real M3 `Type` values from a private `TyCtx` (so the builder's
 * `ty_ref`/`ty_mut` capture types are well formed) seen through a TyView
 * written for this test: a mock adapter over the structural fields of
 * `Type`, with the Copy/drop traits answered by `ty_is_copy` /
 * `ty_needs_drop`.  No front end, Sema or real M4 tables are involved. */

#include <stdio.h>
#include <string.h>

#include "harness.h"
#include "base.h"
#include "arena.h"
#include "diag.h"
#include "intern.h"
#include "srcmap.h"
#include "check/check.h"
#include "sema/hir.h"
#include "sema/hir_core.h"
#include "sema/traits.h"
#include "sema/types.h"
#include "sir/intrin.h"
#include "sir/sir.h"
#include "sir/sirbuild.h"
#include "sir/tyview.h"
#include "syntax/ast.h"

/* The M5d goto builder lives in a separate file; this weak fallback keeps
 * the unit test linkable on its own and is overridden once it exists. */
__attribute__((weak)) void bld_goto_stmt(Bld *b, const struct HirStmt *s) {
    (void)b;
    (void)s;
}

/* ---- test TyView over real Type objects ------------------------------- */

static SirTyKind tvk(void *cx, SirTy t) {
    const Type *ty = ty_prune((const Type *)t);

    (void)cx;
    if (!ty)
        return STK_VOID;
    switch (ty->kind) {
    case TY_PRIM:
        switch ((PrimKind)ty->prim) {
        case P_I8: case P_I16: case P_I32: case P_I64:
        case P_U8: case P_U16: case P_U32: case P_U64:
        case P_ISIZE: case P_USIZE:
            return STK_INT;
        case P_F32: case P_F64:
            return STK_FLOAT;
        case P_BOOL:
            return STK_BOOL;
        case P_CHAR:
            return STK_CHAR;
        default:
            return STK_VOID;
        }
    case TY_STR: return STK_STR;
    case TY_PTR: return STK_PTR;
    case TY_REF:
        return (ty->elem && ty->elem->kind == TY_FN) ? STK_CLOSURE_REF : STK_REF;
    case TY_MUT:
        return (ty->elem && ty->elem->kind == TY_FN) ? STK_CLOSURE_MUT : STK_MUT;
    case TY_OWN:
        return (ty->elem && ty->elem->kind == TY_FN) ? STK_CLOSURE_OWN : STK_OWN;
    case TY_GC:
        return (ty->elem && ty->elem->kind == TY_FN) ? STK_CLOSURE_GC : STK_GC;
    case TY_SLICE: return STK_SLICE;
    case TY_SLICE_MUT: return STK_SLICE_MUT;
    case TY_ARRAY: return STK_ARRAY;
    case TY_TUPLE: return STK_TUPLE;
    case TY_FN: return STK_FN;
    case TY_ADT: return STK_STRUCT;
    case TY_PARAM: return STK_PARAM;
    default: return STK_VOID;
    }
}

static uint32_t tvn(void *cx, SirTy t) {
    const Type *ty = ty_prune((const Type *)t);

    (void)cx;
    if (!ty)
        return 0;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
        return ty->elem ? 1u : 0u;
    case TY_TUPLE: case TY_ADT: return ty->n;
    case TY_FN: return ty->n + 1u;        /* params, then result */
    default: return 0;
    }
}

static SirTy tva(void *cx, SirTy t, uint32_t i) {
    const Type *ty = ty_prune((const Type *)t);

    (void)cx;
    if (!ty)
        return NULL;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
        return i == 0 ? (SirTy)ty->elem : NULL;
    case TY_TUPLE: case TY_ADT:
        return (i < ty->n && ty->kids) ? (SirTy)ty->kids[i] : NULL;
    case TY_FN:
        if (i < ty->n)
            return ty->kids ? (SirTy)ty->kids[i] : NULL;
        if (i == ty->n)
            return (SirTy)ty->elem;
        return NULL;
    default:
        return NULL;
    }
}

static bool tvcopy(void *cx, SirTy t) { return ty_is_copy((TyCtx *)cx, (const Type *)t); }
static bool tvdrop(void *cx, SirTy t) { return ty_needs_drop((TyCtx *)cx, (const Type *)t); }
static bool tvfalse(void *cx, SirTy t) { (void)cx; (void)t; return false; }
static bool tvsat(void *cx, SirTy t, SirReq r) {
    if (r == SRQ_COPY)
        return ty_is_copy((TyCtx *)cx, (const Type *)t);
    (void)cx; (void)t;
    return false;
}
static uint32_t tvslots(void *cx, SirTy t, SirSlot *out, uint32_t cap) {
    (void)cx; (void)t; (void)out; (void)cap;
    return 0;
}
static uint32_t tvdrops(void *cx, SirTy t, uint8_t *mask, uint32_t cap) {
    (void)cx; (void)t; (void)mask; (void)cap;
    return 0;
}
static void tvprint(void *cx, SirTy t, FILE *out) {
    ty_fmt((TyCtx *)cx, (const Type *)t, out);
}

/* ---- fixture ---------------------------------------------------------- */

typedef struct TFx {
    Arena *a;
    Interner *in;
    TyCtx *tc;
    SrcMap *sm;
    Diags *diags;
    TyView view;
    CheckCx cx;
    Pos pos;
    Sym s_x, s_y, s_n, s_k, s_p, s_a, s_f;
    SirTy i32;
    SirTy own_i32;                  /* non-Copy, needs a drop */
    SirTy mut_i32;                  /* non-Copy, no drop */
} TFx;

static void tfx_init(TFx *t) {
    memset(t, 0, sizeof *t);
    t->a = arena_new();
    t->in = intern_new();
    t->tc = tyctx_new(t->a, t->in);
    t->sm = srcmap_new();
    t->diags = diags_new(t->sm);
    t->pos.file = 0;
    t->pos.off = 0;
    t->s_x = intern(t->in, "x", 1);
    t->s_y = intern(t->in, "y", 1);
    t->s_n = intern(t->in, "n", 1);
    t->s_k = intern(t->in, "k", 1);
    t->s_p = intern(t->in, "p", 1);
    t->s_a = intern(t->in, "a", 1);
    t->s_f = intern(t->in, "f", 1);
    t->view.cx = t->tc;
    t->view.kind = tvk;
    t->view.nargs = tvn;
    t->view.arg = tva;
    t->view.is_copy = tvcopy;
    t->view.needs_drop = tvdrop;
    t->view.has_drop_sat = tvfalse;
    t->view.gc_carrying = tvfalse;
    t->view.interior_mut = tvfalse;
    t->view.sat = tvsat;
    t->view.slots = tvslots;
    t->view.drop_slots = tvdrops;
    t->view.print = tvprint;
    t->cx.s = NULL;
    t->cx.sema = NULL;
    t->cx.gen = NULL;
    t->cx.tc = t->tc;
    t->cx.diags = t->diags;
    t->i32 = ty_prim(t->tc, P_I32);
    t->own_i32 = ty_own(t->tc, t->i32);
    t->mut_i32 = ty_mut(t->tc, region_elided(t->tc), t->i32);
}

static void tfx_free(TFx *t) {
    diags_free(t->diags);
    srcmap_free(t->sm);
    tyctx_free(t->tc);
    intern_free(t->in);
    arena_free(t->a);
}

static HirDef *mkdef(TFx *t, DefKind k, Sym name, SirTy ty, uint32_t flags) {
    HirDef *d = arena_alloc(t->a, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = k;
    d->name = name;
    d->ty = (const Type *)ty;
    d->flags = flags;
    d->pos = t->pos;
    return d;
}

static HirExpr *mkexpr(TFx *t, uint32_t kind, SirTy ty) {
    HirExpr *e = arena_alloc(t->a, sizeof *e);

    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->ty = (const Type *)ty;
    e->pos = t->pos;
    return e;
}

static HirExpr *mk_local(TFx *t, HirDef *d) {
    HirExpr *e = mkexpr(t, HX_LOCAL, d->ty);

    e->def = d;
    e->name = d->name;
    return e;
}

static HirExpr *mk_deref(TFx *t, HirExpr *base, SirTy pointee, TyKind pk) {
    HirExpr *e = mkexpr(t, HK_DEREF_BI, pointee);
    HirCore *c = arena_alloc(t->a, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = HK_DEREF_BI;
    c->u.deref.kind = pk;
    e->a = base;
    e->ext = c;
    return e;
}

static HirBlock *mkblock(TFx *t) {
    HirBlock *b = arena_alloc(t->a, sizeof *b);

    memset(b, 0, sizeof *b);
    b->pos = t->pos;
    return b;
}

static HirStmt *mkstmt_expr(TFx *t, HirExpr *e) {
    HirStmt *s = arena_alloc(t->a, sizeof *s);

    memset(s, 0, sizeof *s);
    s->kind = HS_EXPR;
    s->pos = t->pos;
    s->e = e;
    return s;
}

static HirStmt *mkstmt_assign(TFx *t, HirExpr *target, HirExpr *rhs) {
    HirStmt *s = arena_alloc(t->a, sizeof *s);

    memset(s, 0, sizeof *s);
    s->kind = HS_ASSIGN;
    s->pos = t->pos;
    s->e = target;
    s->init = rhs;
    s->op = AS_SET;
    return s;
}

static HirStmt *mkstmt_let(TFx *t, HirDef *bind, HirExpr *init) {
    HirStmt *s = arena_alloc(t->a, sizeof *s);
    HirPat *p = arena_alloc(t->a, sizeof *p);

    memset(s, 0, sizeof *s);
    memset(p, 0, sizeof *p);
    s->kind = HS_LET;
    s->pos = t->pos;
    s->init = init;
    p->kind = HP_BIND;
    p->def = bind;
    p->pos = t->pos;
    p->ty = bind->ty;
    s->pat = p;
    return s;
}

static void block_stmts(TFx *t, HirBlock *blk, HirStmt **st, uint32_t n) {
    HirStmt **v = n ? arena_alloc(t->a, (size_t)n * sizeof *v) : NULL;

    if (n)
        memcpy(v, st, (size_t)n * sizeof *v);
    blk->stmts.v = v;
    blk->stmts.n = n;
}

static HirExpr *mk_closure(TFx *t, SirTy cty) {
    HirExpr *e = mkexpr(t, HX_CLOSURE, cty);

    e->block = mkblock(t);
    return e;
}

static HirDef *closure_param(TFx *t, HirExpr *cl, const char *name, SirTy ty) {
    HirDef *p = mkdef(t, DK_PARAM, intern(t->in, name, strlen(name)), ty, 0);
    HirDef **v = cl->params.n ? arena_alloc(t->a, (size_t)(cl->params.n + 1) * sizeof *v)
                              : arena_alloc(t->a, sizeof *v);

    if (cl->params.n)
        memcpy(v, cl->params.v, (size_t)cl->params.n * sizeof *v);
    v[cl->params.n] = p;
    cl->params.v = v;
    cl->params.n++;
    return p;
}

static void closure_list(TFx *t, HirExpr *cl, const HirDef *const *vars,
                         const int *modes, uint32_t n) {
    uint32_t i;

    cl->caps_written = true;
    cl->ncaps = n;
    cl->caps = n ? arena_alloc(t->a, (size_t)n * sizeof *cl->caps) : NULL;
    for (i = 0; i < n; i++) {
        cl->caps[i].var = (HirDef *)vars[i];
        cl->caps[i].mode = modes[i];
        cl->caps[i].pos = t->pos;
    }
}

/* ---- parent builder --------------------------------------------------- */

static SirBody *parent_new(TFx *t, Bld *b, const char *name) {
    SirBody *body = sir_body_new(t->a, intern(t->in, name, strlen(name)),
                                 SIR_NONE, t->pos, &t->view);

    memset(b, 0, sizeof *b);
    b->a = t->a;
    b->cx = &t->cx;
    b->body = body;
    b->tv = &t->view;
    b->diags = t->diags;
    b->cur = SIR_NONE;
    b->next_defer_copy = SIR_NONE;
    b->locals = map_new_ptr();
    b->labels = map_new_ptr();
    body->entry = bld_new_block(b);
    bld_set_cur(b, body->entry);
    (void)sir_new_local(body, t->i32, 0, (uint16_t)LF_RET, t->pos);
    bld_scope_push(b, BS_FN, SIR_NONE);
    return body;
}

static HirDef *outer_var(TFx *t, Bld *b, Sym name, SirTy ty, bool mutable) {
    HirDef *d = mkdef(t, DK_LOCAL, name, ty, mutable ? DF_MUTABLE : 0);
    SirLocal l = bld_local_of(b, d);

    if (l != SIR_NONE && ty_needs_drop(t->tc, (const Type *)ty))
        bld_reg_owner(b, l);
    return d;
}

static void parent_finish(TFx *t, Bld *b, SirBody *body) {
    (void)t;
    while (b->scopes.n > 0)
        bld_scope_pop(b);
    if (b->cur != SIR_NONE) {
        SirTerm tm;

        memset(&tm, 0, sizeof tm);
        tm.kind = (uint8_t)TM_RETURN;
        tm.org = bld_origin(b, NULL);
        bld_term(b, tm);
    }
    sir_classify_locals(body);
    (void)sir_number(body);
    map_free(b->locals);
    map_free(b->labels);
    vec_free(&b->scopes);
}

static SirTy closure_ty(TFx *t, TyKind wrap, const SirTy *params, uint32_t n,
                        SirTy ret) {
    const Type **pv = n ? arena_alloc(t->a, (size_t)n * sizeof *pv) : NULL;
    const Type *fn;
    uint32_t i;

    for (i = 0; i < n; i++)
        pv[i] = (const Type *)params[i];
    fn = ty_fn(t->tc, pv, n, (const Type *)ret, 0);
    switch (wrap) {
    case TY_REF: return (SirTy)ty_ref(t->tc, region_elided(t->tc), fn);
    case TY_MUT: return (SirTy)ty_mut(t->tc, region_elided(t->tc), fn);
    case TY_OWN: return (SirTy)ty_own(t->tc, fn);
    case TY_GC: return (SirTy)ty_gc(t->tc, fn);
    default: return (SirTy)fn;
    }
}

/* ---- SIR queries ------------------------------------------------------ */

static const SirStmt *find_stmt(const SirBody *b, uint8_t kind) {
    uint32_t bi, si;

    for (bi = 0; bi < b->nblocks; bi++)
        for (si = 0; si < b->blocks[bi].nstmt; si++)
            if (b->blocks[bi].stmt[si].kind == kind)
                return &b->blocks[bi].stmt[si];
    return NULL;
}

static const SirRvalue *find_rv_closure(const SirBody *b) {
    uint32_t bi, si;

    for (bi = 0; bi < b->nblocks; bi++)
        for (si = 0; si < b->blocks[bi].nstmt; si++) {
            const SirStmt *s = &b->blocks[bi].stmt[si];

            if (s->kind == ST_ASSIGN && s->u.assign.rv.kind == RV_CLOSURE)
                return &s->u.assign.rv;
        }
    return NULL;
}

static bool has_deref_assign(const SirBody *b) {
    uint32_t bi, si;

    for (bi = 0; bi < b->nblocks; bi++)
        for (si = 0; si < b->blocks[bi].nstmt; si++) {
            const SirStmt *s = &b->blocks[bi].stmt[si];

            if (s->kind == ST_ASSIGN && s->u.assign.dst.nproj > 0)
                return true;
        }
    return false;
}

static const SirBody *closure_child(const SirBody *b, uint32_t idx) {
    if (idx >= b->nclosures || !b->closures)
        return NULL;
    return b->closures[idx];
}

static uint32_t count_upvars(const SirBody *b) {
    uint32_t i, n = 0;

    for (i = 0; i < b->nlocals; i++)
        if (b->locals[i].flags & LF_UPVAR)
            n++;
    return n;
}

static uint32_t count_loans(const SirBody *b, uint8_t kind, uint8_t flavor) {
    uint32_t i, n = 0;

    for (i = 0; i < b->nloans; i++)
        if (b->loans[i].kind == kind && b->loans[i].flavor == flavor)
            n++;
    return n;
}

static uint32_t find_upvar(const SirBody *b, Sym name) {
    uint32_t i;

    for (i = 0; i < b->nlocals; i++)
        if ((b->locals[i].flags & LF_UPVAR) && b->locals[i].name == name)
            return i;
    return SIR_NONE;
}

/* ---- tests ------------------------------------------------------------ */

/* Shared stack closure, implicit capture of a Copy i32: Q84 says it is
 * captured by shared borrow (not copied), so the parent forms one Shared
 * LV_CAPTURE loan and the child upvar is typed ref(i32). */
static void test_ref_implicit_copy(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *x;
    HirExpr *cl;
    const SirStmt *ref_st;
    const SirBody *ch;
    uint32_t up;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    x = outer_var(&t, &b, t.s_x, t.i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_REF, NULL, 0, t.i32));
    closure_param(&t, cl, "a", t.i32);
    cl->block->tail = mk_local(&t, x);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    CHECK(par->nclosures == 1);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(ch->flags & BODY_CLOSURE);
    CHECK(ch->nargs == 1);
    CHECK(count_upvars(ch) == 1);
    CHECK(count_loans(par, SB_SHARED, LV_CAPTURE) == 1);
    CHECK(count_loans(par, SB_MUT, LV_CAPTURE) == 0);
    ref_st = find_stmt(par, ST_ASSIGN);
    CHECK(ref_st != NULL);
    if (ref_st) {
        CHECK(ref_st->u.assign.rv.kind == RV_REF);
        CHECK(ref_st->u.assign.rv.sub == SB_SHARED);
        CHECK(ref_st->u.assign.rv.loan != SIR_NONE);
    }
    /* The RV_CLOSURE assignment is emitted after the capture temp. */
    {
        const SirRvalue *rv = find_rv_closure(par);

        CHECK(rv != NULL);
        if (rv) {
            uint32_t tmp;

            CHECK(rv->closure == 0);
            CHECK(rv->n == 1);
            if (rv->n == 1)
                CHECK(rv->ops[0].kind == SO_COPY);
            tmp = rv->n == 1 ? rv->ops[0].place.id : SIR_NONE;
            CHECK(tmp < par->nlocals);
            if (tmp < par->nlocals)
                CHECK(tvk(NULL, par->locals[tmp].ty) == STK_REF);  /* ref(i32) temp */
        }
    }
    up = find_upvar(ch, t.s_x);
    CHECK(up != SIR_NONE);
    if (up != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[up].ty) == STK_REF);     /* ref(i32) upvar */
    CHECK(find_stmt(ch, ST_ASSIGN) != NULL);
done:
    tfx_free(&t);
}

/* Exclusive stack closure with an implicit write capture: Mut loan of
 * flavor LV_CAPTURE on the variable, mut(i32) upvar. */
static void test_mut_implicit_write(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *n, *a;
    HirExpr *cl;
    HirStmt *st[1];
    const SirBody *ch;
    uint32_t up;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    n = outer_var(&t, &b, t.s_n, t.i32, true);
    cl = mk_closure(&t, closure_ty(&t, TY_MUT, NULL, 0, t.i32));
    a = closure_param(&t, cl, "a", t.i32);
    st[0] = mkstmt_assign(&t, mk_local(&t, n), mk_local(&t, a));
    block_stmts(&t, cl->block, st, 1);
    cl->block->tail = mk_local(&t, n);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(count_loans(par, SB_MUT, LV_CAPTURE) == 1);
    CHECK(count_loans(par, SB_SHARED, LV_CAPTURE) == 0);
    {   /* the loan is on the variable place */
        uint32_t i;
        bool found = false;

        for (i = 0; i < par->nloans; i++)
            if (par->loans[i].kind == SB_MUT &&
                par->loans[i].flavor == LV_CAPTURE &&
                par->loans[i].place.nproj == 0)
                found = true;
        CHECK(found);
    }
    up = find_upvar(ch, t.s_n);
    CHECK(up != SIR_NONE);
    if (up != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[up].ty) == STK_MUT);
    /* The child assigns through the dereferenced upvar. */
    {
        CHECK(has_deref_assign(ch));
    }
    (void)st;
done:
    tfx_free(&t);
}

/* Exclusive stack closure capturing a read-only Copy i32 by implicit use:
 * Q84 captures it by shared borrow, not by copy. */
static void test_mut_implicit_read_is_shared(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *k;
    HirExpr *cl;
    const SirBody *ch;
    uint32_t up;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    k = outer_var(&t, &b, t.s_k, t.i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_MUT, NULL, 0, t.i32));
    cl->block->tail = mk_local(&t, k);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(count_loans(par, SB_SHARED, LV_CAPTURE) == 1);
    up = find_upvar(ch, t.s_k);
    CHECK(up != SIR_NONE);
    if (up != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[up].ty) == STK_REF);     /* ref(i32) */
done:
    tfx_free(&t);
}

/* Owned closure (implicit): a Copy i32 is copied, a non-Copy owner is
 * moved by the RV_CLOSURE operand. */
static void test_own_implicit(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *k, *p;
    HirExpr *cl;
    HirStmt *st[1];
    const SirBody *ch;
    const SirRvalue *rv = NULL;
    uint32_t bi, si, upk, upp;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    k = outer_var(&t, &b, t.s_k, t.i32, false);
    p = outer_var(&t, &b, t.s_p, t.own_i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_OWN, NULL, 0, t.i32));
    st[0] = mkstmt_expr(&t, mk_deref(&t, mk_local(&t, p), t.i32, TY_OWN));
    block_stmts(&t, cl->block, st, 1);
    cl->block->tail = mk_local(&t, k);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    rv = find_rv_closure(par);
    (void)bi;
    (void)si;
    CHECK(rv != NULL);
    CHECK(par->nclosures == 1);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!rv || !ch)
        goto done;
    CHECK(par->nloans == 0);            /* no borrow captures, no loans */
    CHECK(rv->n == 2);
    if (rv->n == 2) {
        /* First use order: *p then p? The body walks statements then tail,
         * so p (in *p) is seen before k. */
        CHECK(rv->ops[0].kind == SO_MOVE);
        CHECK(rv->ops[1].kind == SO_COPY);
    }
    upk = find_upvar(ch, t.s_k);
    upp = find_upvar(ch, t.s_p);
    CHECK(upk != SIR_NONE);
    CHECK(upp != SIR_NONE);
    if (upk != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[upk].ty) == STK_INT);
    if (upp != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[upp].ty) == STK_OWN);
done:
    tfx_free(&t);
}

/* GC closure (implicit): captures are by value, Copy copied. */
static void test_gc_implicit(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *k;
    HirExpr *cl;
    const SirBody *ch;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    k = outer_var(&t, &b, t.s_k, t.i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_GC, NULL, 0, t.i32));
    cl->block->tail = mk_local(&t, k);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    CHECK(par->nloans == 0);
    CHECK(count_upvars(ch) == 1);
    if (ch) {
        uint32_t up = find_upvar(ch, t.s_k);

        CHECK(up != SIR_NONE);
        if (up != SIR_NONE)
            CHECK(tvk(NULL, ch->locals[up].ty) == STK_INT);
    }
    tfx_free(&t);
}

/* Explicit capture list: `use [&y, ^n]` on a mut closure.  List order is
 * the upvar order; two borrow captures produce one Shared and one Mut
 * LV_CAPTURE loan. */
static void test_explicit_list_borrows(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *n, *y, *a;
    HirExpr *cl;
    HirStmt *st[1];
    const HirDef *vars[2];
    int modes[2];
    const SirBody *ch;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    n = outer_var(&t, &b, t.s_n, t.i32, true);
    y = outer_var(&t, &b, t.s_y, t.i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_MUT, NULL, 0, t.i32));
    a = closure_param(&t, cl, "a", t.i32);
    vars[0] = y;
    modes[0] = HCAP_REF;
    vars[1] = n;
    modes[1] = HCAP_MUT;
    closure_list(&t, cl, vars, modes, 2);
    st[0] = mkstmt_assign(&t, mk_local(&t, n), mk_local(&t, a));
    block_stmts(&t, cl->block, st, 1);
    cl->block->tail = mk_local(&t, y);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(count_upvars(ch) == 2);
    CHECK(count_loans(par, SB_SHARED, LV_CAPTURE) == 1);
    CHECK(count_loans(par, SB_MUT, LV_CAPTURE) == 1);
    /* List order: y' upvar is before n's (after _0 and param a). */
    {
        uint32_t uy = find_upvar(ch, t.s_y);
        uint32_t un = find_upvar(ch, t.s_n);

        CHECK(uy != SIR_NONE);
        CHECK(un != SIR_NONE);
        if (uy != SIR_NONE && un != SIR_NONE) {
            CHECK(uy < un);
            CHECK(tvk(NULL, ch->locals[uy].ty) == STK_REF);
            CHECK(tvk(NULL, ch->locals[un].ty) == STK_MUT);
        }
    }
done:
    tfx_free(&t);
}

/* Explicit by-value entry in a shared stack closure: a non-Copy owner is
 * moved into the stack environment (spec/language.md §7.6). */
static void test_explicit_list_by_value_move(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *p;
    HirExpr *cl;
    const HirDef *vars[1];
    int modes[1];
    const SirBody *ch;
    uint32_t up;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    p = outer_var(&t, &b, t.s_p, t.own_i32, false);
    cl = mk_closure(&t, closure_ty(&t, TY_REF, NULL, 0, t.i32));
    vars[0] = p;
    modes[0] = HCAP_MOVE;
    closure_list(&t, cl, vars, modes, 1);
    cl->block->tail = mk_deref(&t, mk_local(&t, p), t.i32, TY_OWN);

    bld_closure(&b, cl, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(par->nloans == 0);            /* by-value: no borrow, no loan */
    CHECK(count_upvars(ch) == 1);
    up = find_upvar(ch, t.s_p);
    CHECK(up != SIR_NONE);
    if (up != SIR_NONE)
        CHECK(tvk(NULL, ch->locals[up].ty) == STK_OWN);     /* by value */
    /* The RV_CLOSURE operand moves the owner. */
    {
        const SirRvalue *rv = find_rv_closure(par);

        CHECK(rv != NULL);
        if (rv) {
            CHECK(rv->n == 1);
            if (rv->n == 1)
                CHECK(rv->ops[0].kind == SO_MOVE);
        }
    }
done:
    tfx_free(&t);
}

/* Nested closure: an inner mut closure capturing an outer var forces the
 * outer mut closure to capture it exclusively; the inner capture is a Mut
 * loan on the dereferenced outer upvar, and both child bodies verify. */
static void test_nested_closure(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *n;
    HirExpr *outer, *inner;
    const SirBody *ch, *ch2;

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    n = outer_var(&t, &b, t.s_n, t.i32, true);
    {
        SirTy inner_ty = closure_ty(&t, TY_MUT, NULL, 0, t.i32);
        SirTy outer_ty = closure_ty(&t, TY_MUT, &t.i32, 1, inner_ty);
        HirDef *a;
        HirStmt *st[1];

        outer = mk_closure(&t, outer_ty);
        a = closure_param(&t, outer, "a", t.i32);
        inner = mk_closure(&t, inner_ty);
        st[0] = mkstmt_assign(&t, mk_local(&t, n), mk_local(&t, a));
        block_stmts(&t, inner->block, st, 1);
        inner->block->tail = mk_local(&t, n);
        /* The outer body tail is the inner closure literal. */
        outer->block->tail = inner;
    }

    bld_closure(&b, outer, NULL);
    parent_finish(&t, &b, par);

    CHECK(sir_verify(par, stderr) == 0);
    CHECK(par->nclosures == 1);
    CHECK(count_loans(par, SB_MUT, LV_CAPTURE) == 1);
    ch = closure_child(par, 0);
    CHECK(ch != NULL);
    if (!ch)
        goto done;
    CHECK(ch->nclosures == 1);
    CHECK(count_loans(ch, SB_MUT, LV_CAPTURE) == 1);
    CHECK(count_upvars(ch) == 1);
    ch2 = closure_child(ch, 0);
    CHECK(ch2 != NULL);
    if (ch2) {
        uint32_t up = find_upvar(ch2, t.s_n);

        /* The inner body also reads the outer closure's parameter `a`. */
        CHECK(count_upvars(ch2) == 2);
        CHECK(up != SIR_NONE);
        if (up != SIR_NONE)
            CHECK(tvk(NULL, ch2->locals[up].ty) == STK_MUT);
    }
done:
    tfx_free(&t);
}

/* Capture analysis directly: kinds, modes and deterministic order. */
static void test_capture_analysis(void) {
    TFx t;
    Bld b;
    SirBody *par;
    HirDef *x, *p, *k, *a;
    HirExpr *cl;
    HirCapture *caps = NULL;
    uint32_t n = 0;
    HirStmt *st[1];

    tfx_init(&t);
    par = parent_new(&t, &b, "main");
    x = outer_var(&t, &b, t.s_x, t.i32, false);
    p = outer_var(&t, &b, t.s_p, t.own_i32, false);
    k = outer_var(&t, &b, t.s_k, t.i32, false);

    /* ref closure: used Copy and non-Copy vars all become HCAP_REF. */
    cl = mk_closure(&t, closure_ty(&t, TY_REF, NULL, 0, t.i32));
    st[0] = mkstmt_expr(&t, mk_deref(&t, mk_local(&t, p), t.i32, TY_OWN));
    block_stmts(&t, cl->block, st, 1);
    cl->block->tail = mk_local(&t, x);
    bld_capture_analyze(&b, cl, &caps, &n);
    CHECK(n == 2);
    if (n == 2) {
        CHECK(caps[0].var == p && caps[0].mode == HCAP_REF);
        CHECK(caps[1].var == x && caps[1].mode == HCAP_REF);
    }

    /* own closure: p (non-Copy) moves, k (Copy) copies. */
    cl = mk_closure(&t, closure_ty(&t, TY_OWN, NULL, 0, t.i32));
    st[0] = mkstmt_expr(&t, mk_deref(&t, mk_local(&t, p), t.i32, TY_OWN));
    block_stmts(&t, cl->block, st, 1);
    cl->block->tail = mk_local(&t, k);
    bld_capture_analyze(&b, cl, &caps, &n);
    CHECK(n == 2);
    if (n == 2) {
        CHECK(caps[0].var == p && caps[0].mode == HCAP_MOVE);
        CHECK(caps[1].var == k && caps[1].mode == HCAP_COPY);
    }

    /* A variable declared inside the body is not a capture; the closure
     * parameter is not one either. */
    cl = mk_closure(&t, closure_ty(&t, TY_OWN, NULL, 0, t.i32));
    a = closure_param(&t, cl, "a", t.i32);
    {
        HirDef *local = mkdef(&t, DK_LOCAL, t.s_y, t.i32, 0);

        st[0] = mkstmt_let(&t, local, mk_local(&t, a));
        block_stmts(&t, cl->block, st, 1);
        cl->block->tail = mk_local(&t, local);
    }
    bld_capture_analyze(&b, cl, &caps, &n);
    CHECK(n == 0);

    /* Explicit list: order preserved, by-value entry normalized by Copy,
     * impossible entries normalized to a valid mode. */
    cl = mk_closure(&t, closure_ty(&t, TY_REF, NULL, 0, t.i32));
    {
        const HirDef *vars[3];
        int modes[3];

        vars[0] = k;
        modes[0] = HCAP_MOVE;       /* by value, Copy -> HCAP_COPY */
        vars[1] = x;
        modes[1] = HCAP_REF;
        vars[2] = p;
        modes[2] = HCAP_MUT;        /* invalid in ref: normalized to REF */
        closure_list(&t, cl, vars, modes, 3);
        cl->block->tail = mk_local(&t, x);
    }
    bld_capture_analyze(&b, cl, &caps, &n);
    CHECK(n == 3);
    if (n == 3) {
        CHECK(caps[0].var == k && caps[0].mode == HCAP_COPY);
        CHECK(caps[1].var == x && caps[1].mode == HCAP_REF);
        CHECK(caps[2].var == p && caps[2].mode == HCAP_REF);
    }

    parent_finish(&t, &b, par);
    tfx_free(&t);
}

int main(void) {
    test_ref_implicit_copy();
    test_mut_implicit_write();
    test_mut_implicit_read_is_shared();
    test_own_implicit();
    test_gc_implicit();
    test_explicit_list_borrows();
    test_explicit_list_by_value_move();
    test_nested_closure();
    test_capture_analysis();
    TEST_MAIN_END();
}
