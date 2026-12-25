/* Closure capture analysis: free variables and their capture modes
 * (spec/language.md §7.6, §9.5, Q84, Q123; spec/borrow-checker.md §10.6;
 * compiler/docs/sir.md "Closures").
 *
 * `bld_capture_analyze` walks a typed closure literal's body and returns the
 * captures in the final form the closure builder needs: a `HirCapture` array
 * (arena-owned) whose modes are the capture modes of the closure kind, one
 * entry per upvar local of the child `SirBody`:
 *
 *   HCAP_REF captured by shared borrow: upvar local type ref(_, V)
 *   HCAP_MUT captured by exclusive borrow: upvar local type mut(_, V)
 *   HCAP_COPY captured by value, Copy V: upvar local type V
 *   HCAP_MOVE captured by value, non-Copy V: upvar local type V
 *
 * The modes of `HirCapture` in the sema tree are the *use* modes of the type checker's
 * analysis (shared/exclusive/copy/move, plus "default"), not the capture
 * modes of a specific closure kind; this file is the one place that applies
 * the Q84 rules to a kind:
 *
 *   - a shared stack closure (`ref(a, f)`) captures every used outer place
 *     by shared borrow, including `Copy` values (Q84);
 *   - an exclusive stack closure (`mut(a, f)`) captures a place the body
 *     writes or exclusively borrows by exclusive borrow, and every other
 *     used place by shared borrow;
 *   - `own((A) -> R)` and `gc((A) -> R)` capture every used outer place by
 *     value: Copy values are copied, every other value is moved.
 *
 * An explicit capture list `(params) use [...]` overrides the defaults entry
 * by entry (spec/language.md §7.6, Q107): `x` is a by-value entry, `&x` a
 * shared borrow and `^x` an exclusive borrow. The list must agree with the
 * closure kind; that check and the "list names every used outer variable"
 * check are the type checker's (E014, E018, E300, sema/closure.c and sema/capture.c), so
 * this analysis does not report diagnostics. For an invalid program that
 * still reaches the builder, an impossible entry is normalized to the
 * closest mode that keeps the SIR structurally valid (a borrow entry in an
 * own/gc closure becomes a by-value capture, `^x` in a shared closure
 * becomes a shared capture) and any used variable the list forgot is
 * appended with the default mode of the kind.
 *
 * Captures of nested closure literals are merged: the inner closure's
 * resolved captures are what the outer body uses, so an inner shared borrow
 * of an outer variable is a shared use, an inner exclusive borrow an
 * exclusive use, and an inner move a move. A variable declared in the
 * closure body (let/for/match binder) or a parameter of the closure itself
 * is never a capture. Globals and items are not captured.
 *
 * Order of the returned array: the written list order when a list is
 * present, otherwise first-use order in a source-order walk of the body.
 * The order is deterministic and is the order of the child body's upvar
 * locals and of the `RV_CLOSURE` operands. */

#include <string.h>

#include "build_capture.h"

#include "map.h"
#include "vec.h"
#include "sema/hir_core.h"
#include "sema/types.h"
#include "syntax/ast.h"

/* ---- closure kind ---------------------------------------------------- */

static BldClosureKind kind_of_tykind(TyKind k) {
    switch (k) {
    case TY_REF:
        return BLD_CLOSURE_REF;
    case TY_MUT:
        return BLD_CLOSURE_MUT;
    case TY_OWN:
        return BLD_CLOSURE_OWN;
    case TY_GC:
        return BLD_CLOSURE_GC;
    default:
        return BLD_CLOSURE_PLAIN;
    }
}

BldClosureKind bld_closure_kind(const Bld *b, const struct HirExpr *closure) {
    const TyView *tv = b ? b->tv : NULL;

    if (!closure)
        return BLD_CLOSURE_PLAIN;
    if (closure->ty && tv && tv->kind) {
        switch (tv->kind(tv->cx, closure->ty)) {
        case STK_CLOSURE_REF:
            return BLD_CLOSURE_REF;
        case STK_CLOSURE_MUT:
            return BLD_CLOSURE_MUT;
        case STK_CLOSURE_OWN:
            return BLD_CLOSURE_OWN;
        case STK_CLOSURE_GC:
            return BLD_CLOSURE_GC;
        case STK_FN:
            return BLD_CLOSURE_PLAIN;
        default:
            break;
        }
    }
    if (closure->kind == HK_CLOSURE_CORE) {
        const HirCore *c = hir_core(closure);

        if (c && c->kind == HK_CLOSURE_CORE)
            return kind_of_tykind(c->u.closure.kind);
    }
    return BLD_CLOSURE_PLAIN;
}

/* ---- small helpers --------------------------------------------------- */

static Arena *cap_arena(const Bld *b) {
    if (!b)
        return NULL;
    if (b->a)
        return b->a;
    if (b->body)
        return b->body->arena;
    return NULL;
}

static bool cap_is_copy(const Bld *b, SirTy t) {
    if (!b || !b->tv || !b->tv->is_copy || !t)
        return false;
    return b->tv->is_copy(b->tv->cx, t);
}

static SirTy cap_var_ty(const HirDef *d) {
    if (!d)
        return NULL;
    if (d->ty)
        return d->ty;
    if (d->as.local.ty)
        return d->as.local.ty->ty;
    return NULL;
}

static bool cap_is_local_def(const HirDef *d) {
    return d && (d->kind == DK_LOCAL || d->kind == DK_PARAM);
}

/* Requirement placed on an outer local by one use in the body. Higher wins
 * when the same variable is used several ways. */
enum { CREQ_COPY = 0, CREQ_SHARED = 1, CREQ_MOVE = 2, CREQ_EXCLUSIVE = 3 };

typedef struct CapUse {
    const HirDef *var;
    uint8_t req;
    Pos pos;
} CapUse;

typedef struct CapWalk {
    Bld *b;
    const HirExpr *lit;
    VEC(CapUse) uses;
    Map *decls;                     /* locals declared inside this body */
} CapWalk;

static const HirCapture *closure_caps_of(const HirExpr *lit, uint32_t *n) {
    const HirCore *c;

    *n = 0;
    if (!lit)
        return NULL;
    if (lit->kind == HX_CLOSURE) {
        *n = lit->ncaps;
        return lit->caps;
    }
    if (lit->kind == HK_CLOSURE_CORE) {
        c = hir_core(lit);
        if (c && c->kind == HK_CLOSURE_CORE) {
            *n = c->u.closure.ncaps;
            return c->u.closure.caps;
        }
    }
    return NULL;
}

static bool cap_is_param(const HirExpr *lit, const HirDef *d) {
    uint32_t i;

    if (!lit || !d)
        return false;
    for (i = 0; i < lit->params.n; i++)
        if (lit->params.v[i] == d)
            return true;
    return false;
}

static bool cap_declared(const CapWalk *w, const HirDef *d) {
    return w && w->decls && d && map_has(w->decls, d);
}

static void cap_note_decl(CapWalk *w, const HirDef *d) {
    if (!w || !d || !cap_is_local_def(d) || !w->decls)
        return;
    if (!map_has(w->decls, d))
        map_put(w->decls, d, (void *)1);
}

static CapUse *cap_find_use(CapWalk *w, const HirDef *d) {
    size_t i;

    for (i = 0; i < w->uses.n; i++)
        if (w->uses.v[i].var == d)
            return &w->uses.v[i];
    return NULL;
}

static void cap_add_use(CapWalk *w, const HirDef *d, uint8_t req, Pos pos) {
    CapUse *u;

    if (!w || !cap_is_local_def(d))
        return;
    if (cap_is_param(w->lit, d) || cap_declared(w, d))
        return;
    u = cap_find_use(w, d);
    if (u) {
        if (req > u->req)
            u->req = req;
        return;
    }
    {
        CapUse nu;

        nu.var = d;
        nu.req = req;
        nu.pos = pos;
        vec_push(&w->uses, nu);
    }
}

static bool cap_listed(const HirCapture *list, uint32_t n, const HirDef *var) {
    uint32_t i;

    for (i = 0; i < n; i++)
        if (list && list[i].var == var)
            return true;
    return false;
}

static uint8_t cap_final_mode(BldClosureKind kind, uint8_t req, bool copy) {
    switch (kind) {
    case BLD_CLOSURE_REF:
        return (uint8_t)HCAP_REF;
    case BLD_CLOSURE_MUT:
        return req == CREQ_EXCLUSIVE ? (uint8_t)HCAP_MUT : (uint8_t)HCAP_REF;
    case BLD_CLOSURE_OWN:
    case BLD_CLOSURE_GC:
    case BLD_CLOSURE_PLAIN:
    default:
        return copy ? (uint8_t)HCAP_COPY : (uint8_t)HCAP_MOVE;
    }
}

static uint8_t cap_listed_mode(BldClosureKind kind, int mode, bool copy) {
    switch (mode) {
    case HCAP_REF:
        if (kind == BLD_CLOSURE_OWN || kind == BLD_CLOSURE_GC)
            return copy ? (uint8_t)HCAP_COPY : (uint8_t)HCAP_MOVE;
        return (uint8_t)HCAP_REF;
    case HCAP_MUT:
        if (kind == BLD_CLOSURE_OWN || kind == BLD_CLOSURE_GC)
            return copy ? (uint8_t)HCAP_COPY : (uint8_t)HCAP_MOVE;
        if (kind == BLD_CLOSURE_REF)
            return (uint8_t)HCAP_REF;
        return (uint8_t)HCAP_MUT;
    case HCAP_COPY:
    case HCAP_MOVE:
    case HCAP_DEFAULT:
    default:
        return copy ? (uint8_t)HCAP_COPY : (uint8_t)HCAP_MOVE;
    }
}

/* ---- body walk ------------------------------------------------------- */

enum { CW_VALUE, CW_SHARED, CW_EXCL };

static void cap_walk_expr(CapWalk *w, const HirExpr *e, int cx);

static uint8_t cap_use_req(const CapWalk *w, const HirExpr *e, int cx) {
    SirTy t;
    bool copy;

    if (cx == CW_EXCL)
        return (uint8_t)CREQ_EXCLUSIVE;
    t = e && e->ty ? e->ty : cap_var_ty(e ? e->def : NULL);
    copy = cap_is_copy(w->b, t);
    if (cx == CW_VALUE) {
        if (e && (e->flags2 & F2_USE_MOVE))
            return (uint8_t)CREQ_MOVE;
        if (e && (e->flags2 & F2_USE_COPY))
            return (uint8_t)CREQ_COPY;
        return copy ? (uint8_t)CREQ_COPY : (uint8_t)CREQ_MOVE;
    }
    return copy ? (uint8_t)CREQ_COPY : (uint8_t)CREQ_SHARED;
}

static void cap_walk_block(CapWalk *w, const HirBlock *blk);
static void cap_walk_stmt(CapWalk *w, const HirStmt *st);
static void cap_analyze_into(Bld *b, const HirExpr *lit, Arena *ar,
                             HirCapture **out, uint32_t *n);

/* Merge the captures of a nested closure literal into this walk. The inner
 * closure's final modes say how the outer body uses each variable when it
 * builds the inner environment, so they map one-to-one onto requirements. */
static void cap_walk_nested(CapWalk *w, const HirExpr *inner) {
    Arena *ar = cap_arena(w->b);
    HirCapture *caps = NULL;
    uint32_t n = 0, i;

    if (!inner)
        return;
    cap_analyze_into(w->b, inner, ar, &caps, &n);
    for (i = 0; i < n; i++) {
        uint8_t req;

        switch ((int)caps[i].mode) {
        case HCAP_REF:
            req = (uint8_t)CREQ_SHARED;
            break;
        case HCAP_MUT:
            req = (uint8_t)CREQ_EXCLUSIVE;
            break;
        case HCAP_MOVE:
            req = (uint8_t)CREQ_MOVE;
            break;
        case HCAP_COPY:
        default:
            req = (uint8_t)CREQ_COPY;
            break;
        }
        cap_add_use(w, caps[i].var, req, caps[i].pos);
    }
}

static void cap_note_pat(CapWalk *w, const HirPat *p) {
    uint32_t i;

    if (!p)
        return;
    if (p->kind == HP_BIND && p->def)
        cap_note_decl(w, p->def);
    if (p->lit)
        cap_walk_expr(w, p->lit, CW_VALUE);
    if (p->lit2)
        cap_walk_expr(w, p->lit2, CW_VALUE);
    for (i = 0; i < p->n; i++)
        cap_note_pat(w, p->kids[i]);
}

static void cap_walk_arms(CapWalk *w, const HirArm *arms, uint32_t narms) {
    uint32_t i;

    for (i = 0; i < narms; i++) {
        cap_note_pat(w, arms[i].pat);
        cap_walk_expr(w, arms[i].guard, CW_VALUE);
        cap_walk_expr(w, arms[i].body, CW_VALUE);
    }
}

static void cap_walk_list(CapWalk *w, const HirExpr *e) {
    uint32_t i;

    for (i = 0; i < e->list.n; i++)
        cap_walk_expr(w, e->list.v[i], CW_VALUE);
}

static void cap_walk_core(CapWalk *w, const HirExpr *e, int cx) {
    const HirCore *c = hir_core(e);
    uint32_t i;

    if (!c)
        return;
    switch (e->kind) {
    case HK_REQCALL:
        for (i = 0; i < c->u.reqcall.args.n; i++)
            cap_walk_expr(w, c->u.reqcall.args.v[i], CW_VALUE);
        break;
    case HK_INDEX_BI: {
        const HirExpr *key = c->u.index.key ? c->u.index.key : e->b;

        cap_walk_expr(w, e->a, cx == CW_VALUE ? CW_SHARED : cx);
        cap_walk_expr(w, key, CW_VALUE);
        break;
    }
    case HK_VIEW:
        cap_walk_expr(w, e->a, cx == CW_VALUE ? CW_SHARED : cx);
        cap_walk_expr(w, c->u.view.lo, CW_VALUE);
        cap_walk_expr(w, c->u.view.hi, CW_VALUE);
        break;
    default:
        break;
    }
}

static void cap_walk_expr(CapWalk *w, const HirExpr *e, int cx) {
    const HirCore *c;

    if (!e)
        return;
    switch (e->kind) {
    case HX_LOCAL:
        if (e->def)
            cap_add_use(w, e->def, cap_use_req(w, e, cx), e->pos);
        return;
    case HX_DEF:
    case HX_QUAL:
        if (e->def && cap_is_local_def(e->def)) {
            cap_add_use(w, e->def, cap_use_req(w, e, cx), e->pos);
            return;
        }
        if (e->kind == HX_QUAL && e->a) {
            cap_walk_expr(w, e->a, cx == CW_VALUE ? CW_SHARED : cx);
            return;
        }
        return;
    case HX_CLOSURE:
    case HK_CLOSURE_CORE:
        cap_walk_nested(w, e);
        return;
    case HK_BORROW_CORE:
        c = hir_core(e);
        if (c && c->kind == HK_BORROW_CORE)
            cap_walk_expr(w, e->a, c->u.borrow.excl ? CW_EXCL : CW_SHARED);
        else
            cap_walk_expr(w, e->a, cx);
        return;
    case HK_COERCE:
        c = hir_core(e);
        if (c && c->kind == HK_COERCE && c->u.coerce.operand) {
            cap_walk_expr(w, c->u.coerce.operand, cx);
            return;
        }
        break;
    case HK_INDEX_BI:
    case HK_VIEW:
        cap_walk_core(w, e, cx);
        return;
    case HK_REQCALL:
        cap_walk_core(w, e, cx);
        return;
    case HX_UNARY:
        if (e->op == (uint32_t)UN_MUTADDR)
            cap_walk_expr(w, e->a, CW_EXCL);
        else if (e->op == (uint32_t)UN_ADDR)
            cap_walk_expr(w, e->a, CW_SHARED);
        else
            cap_walk_expr(w, e->a, CW_VALUE);
        return;
    case HX_DEREF:
    case HK_DEREF_BI:
        cap_walk_expr(w, e->a, CW_VALUE);
        return;
    case HX_INDEX:
        cap_walk_expr(w, e->a, cx == CW_VALUE ? CW_SHARED : cx);
        cap_walk_expr(w, e->b, CW_VALUE);
        return;
    case HX_MEMBER:
    case HK_FIELD_TUPLE:
        cap_walk_expr(w, e->a, cx == CW_VALUE ? CW_SHARED : cx);
        return;
    case HX_MATCH:
        cap_walk_expr(w, e->a, CW_VALUE);
        cap_walk_arms(w, e->arms, e->narms);
        return;
    case HX_BLOCK:
        cap_walk_block(w, e->block);
        return;
    case HX_TYPE:
    case HX_ERR:
        return;
    default:
        break;
    }
    cap_walk_expr(w, e->a, CW_VALUE);
    cap_walk_expr(w, e->b, CW_VALUE);
    cap_walk_expr(w, e->c, CW_VALUE);
    cap_walk_list(w, e);
    cap_walk_block(w, e->block);
    cap_walk_arms(w, e->arms, e->narms);
}

static void cap_walk_block(CapWalk *w, const HirBlock *blk) {
    uint32_t i;

    if (!blk)
        return;
    for (i = 0; i < blk->stmts.n; i++)
        cap_walk_stmt(w, blk->stmts.v[i]);
    cap_walk_expr(w, blk->tail, CW_VALUE);
}

static void cap_walk_stmt(CapWalk *w, const HirStmt *st) {
    uint32_t i;

    if (!st)
        return;
    switch (st->kind) {
    case HS_ITEM:
    case HS_WHEN_CT:
        return;
    case HS_LET:
        cap_walk_expr(w, st->init, CW_VALUE);
        cap_note_pat(w, st->pat);
        return;
    case HS_ASSIGN:
        /* st->e is the assigned place, st->init the value. */
        cap_walk_expr(w, st->e, CW_EXCL);
        cap_walk_expr(w, st->init, CW_VALUE);
        return;
    case HS_FOR:
        cap_note_decl(w, st->def);
        cap_walk_expr(w, st->e, CW_VALUE);
        cap_walk_block(w, st->then);
        return;
    case HS_IF:
        cap_walk_expr(w, st->e, CW_VALUE);
        cap_walk_block(w, st->then);
        cap_walk_block(w, st->els);
        return;
    case HS_WHILE:
        cap_walk_expr(w, st->e, CW_VALUE);
        cap_walk_block(w, st->then);
        return;
    case HS_DEFER:
    case HS_UNSAFE:
    case HS_BLOCK:
        cap_walk_block(w, st->then);
        return;
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_ASM:
        if (st->asm_s) {
            for (uint32_t i = 0; i < st->asm_s->nops; i++) {
                const HirAsmOp *op = &st->asm_s->ops[i];
                if (op->expr)
                    cap_walk_expr(w, op->expr,
                                  (op->kind == HASM_OUT || op->kind == HASM_INOUT ||
                                   op->kind == HASM_LATEOUT) ? CW_EXCL : CW_VALUE);
            }
        }
        return;
    case HS_GOTO:
    case HS_LABEL:
        cap_walk_block(w, st->then);
        return;
    default:
        break;
    }
    cap_walk_expr(w, st->e, CW_VALUE);
    cap_walk_expr(w, st->init, CW_VALUE);
    cap_note_pat(w, st->pat);
    cap_walk_block(w, st->then);
    cap_walk_block(w, st->els);
    if (st->kids)
        for (i = 0; i < st->kids->n; i++)
            cap_walk_stmt(w, st->kids->v[i]);
}

/* ---- result assembly ------------------------------------------------- */

typedef struct CapVec { HirCapture *v; size_t n, cap; } CapVec;

static void cap_push_final(CapVec *out, const HirDef *var, uint8_t mode, Pos pos) {
    HirCapture c;
    size_t i;

    if (!var)
        return;
    for (i = 0; i < out->n; i++)
        if (out->v[i].var == var)
            return;
    c.var = (HirDef *)var;
    c.mode = (int)mode;
    c.pos = pos;
    vec_push(out, c);
}

static void cap_assemble(CapWalk *w, const HirExpr *lit, BldClosureKind kind,
                         Arena *ar, HirCapture **out, uint32_t *n) {
    CapVec fin = { NULL, 0, 0 };
    uint32_t nlist = 0, i;
    const HirCapture *list = closure_caps_of(lit, &nlist);

    if (lit && lit->caps_written && list) {
        for (i = 0; i < nlist; i++) {
            const HirDef *var = list[i].var;
            bool copy;

            if (!var || !cap_is_local_def(var))
                continue;
            copy = cap_is_copy(w->b, cap_var_ty(var));
            cap_push_final(&fin, var,
                           cap_listed_mode(kind, list[i].mode, copy),
                           list[i].pos);
        }
        /* A used variable the list forgot is invalid (E018); keep the body
         * structurally lowerable by appending it with the kind's default. */
        for (i = 0; i < (uint32_t)w->uses.n; i++) {
            const CapUse *u = &w->uses.v[i];

            if (cap_listed(list, nlist, u->var))
                continue;
            cap_push_final(&fin, u->var,
                           cap_final_mode(kind, u->req,
                                          cap_is_copy(w->b, cap_var_ty(u->var))),
                           u->pos);
        }
    } else {
        for (i = 0; i < (uint32_t)w->uses.n; i++) {
            const CapUse *u = &w->uses.v[i];

            cap_push_final(&fin, u->var,
                           cap_final_mode(kind, u->req,
                                          cap_is_copy(w->b, cap_var_ty(u->var))),
                           u->pos);
        }
    }

    *out = NULL;
    *n = 0;
    if (!ar || fin.n == 0) {
        vec_free(&fin);
        return;
    }
    if (fin.n > UINT32_MAX) {
        vec_free(&fin);
        return;
    }
    {
        HirCapture *arr = (HirCapture *)arena_alloc(ar, fin.n * sizeof *arr);

        memcpy(arr, fin.v, fin.n * sizeof *arr);
        *out = arr;
        *n = (uint32_t)fin.n;
    }
    vec_free(&fin);
}

static void cap_analyze_into(Bld *b, const HirExpr *lit, Arena *ar,
                             HirCapture **out, uint32_t *n) {
    CapWalk w;
    BldClosureKind kind;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!lit) {
        return;
    }
    memset(&w, 0, sizeof w);
    w.b = b;
    w.lit = lit;
    w.decls = map_new_ptr();
    kind = bld_closure_kind(b, lit);
    cap_walk_block(&w, lit->block);
    if (out && n)
        cap_assemble(&w, lit, kind, ar, out, n);
    vec_free(&w.uses);
    map_free(w.decls);
}

void bld_capture_analyze(Bld *b, const struct HirExpr *closure, HirCapture **out,
                         uint32_t *n) {
    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!b || !closure || !out || !n)
        return;
    if (closure->kind != HX_CLOSURE && closure->kind != HK_CLOSURE_CORE)
        return;
    cap_analyze_into(b, closure, cap_arena(b), out, n);
}
