#include "sema/closure.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/traits.h"
#include "syntax/ast.h"

/* M3c C09: free-variable analysis of a typed closure body (§7.6, Q84).
   Every reference to a DK_LOCAL/DK_PARAM that is not the closure's own
   parameter and is not declared inside its body is a capture.  The mode is
   what the body's use needs: an exclusive write/`^` borrow is CM_EXCLUSIVE,
   a by-value use of a non-Copy value is CM_MOVE, and a read is CM_COPY for a
   Copy type or CM_SHARED otherwise.  A nested closure is analysed as a whole
   and its captures are merged, so an outer variable caught by the inner one
   is a capture of the outer closure too. */

typedef enum WalkCx { WC_VALUE, WC_SHARED, WC_EXCL } WalkCx;

typedef struct CapWalk {
    Tc *tc;
    HirExpr *lit;
    CaptureSet *out;
    VEC(HirDef *) decls;               /* locals declared inside this body */
} CapWalk;

static CaptureMode merge_mode(CaptureMode a, CaptureMode b) {
    if (a == CM_EXCLUSIVE || b == CM_EXCLUSIVE)
        return CM_EXCLUSIVE;
    if (a == CM_MOVE || b == CM_MOVE)
        return CM_MOVE;
    return a;
}

static bool is_param(const HirExpr *lit, const HirDef *d) {
    for (uint32_t i = 0; lit && i < lit->params.n; i++)
        if (lit->params.v[i] == d)
            return true;
    return false;
}

static bool is_declared(const CapWalk *w, const HirDef *d) {
    for (size_t i = 0; i < w->decls.n; i++)
        if (w->decls.v[i] == d)
            return true;
    return false;
}

static void note_decl(CapWalk *w, HirDef *d) {
    if (d && !is_declared(w, d))
        vec_push(&w->decls, d);
}

static Capture *find_cap(CaptureSet *cs, HirDef *d) {
    for (size_t i = 0; i < cs->v.n; i++)
        if (cs->v.v[i].var == d)
            return &cs->v.v[i];
    return NULL;
}

/* Records a use of a place that lives outside the closure.  Values declared
   inside the body, or the closure's own parameters, are not captures. */
static void add_capture(CapWalk *w, HirDef *d, CaptureMode mode, Pos pos) {
    Capture *c;

    if (!d || (d->kind != DK_LOCAL && d->kind != DK_PARAM))
        return;
    if (is_param(w->lit, d) || is_declared(w, d))
        return;
    c = find_cap(w->out, d);
    if (!c) {
        Capture nc;

        nc.var = d;
        nc.mode = mode;
        nc.pos = pos;
        vec_push(&w->out->v, nc);
        return;
    }
    c->mode = merge_mode(c->mode, mode);
}

static CaptureMode use_mode(const CapWalk *w, const HirExpr *e, WalkCx cx) {
    const Type *t = e ? ty_prune(e->ty) : NULL;
    bool copy;

    if (cx == WC_EXCL)
        return CM_EXCLUSIVE;
    copy = t && t->kind != TY_ERR && t->kind != TY_VAR &&
           ty_is_copy(w->tc->tctx, t);
    if (cx == WC_VALUE) {
        if (e->flags2 & F2_USE_MOVE)
            return CM_MOVE;
        if (e->flags2 & F2_USE_COPY)
            return CM_COPY;
        return copy ? CM_COPY : CM_MOVE;
    }
    return copy ? CM_COPY : CM_SHARED;
}

static void walk_expr(CapWalk *w, HirExpr *e, WalkCx cx);
static void walk_block(CapWalk *w, HirBlock *b);
static void walk_stmt(CapWalk *w, HirStmt *st);

static void note_pat(CapWalk *w, const HirPat *p) {
    if (!p)
        return;
    if (p->kind == HP_BIND && p->def)
        note_decl(w, p->def);
    for (uint32_t i = 0; i < p->n; i++)
        note_pat(w, p->kids[i]);
}

static void walk_exprs(CapWalk *w, HirExpr **v, uint32_t n) {
    for (uint32_t i = 0; i < n; i++)
        walk_expr(w, v[i], WC_VALUE);
}

static void walk_nested(CapWalk *w, HirExpr *inner) {
    CaptureSet sub = capture_analyze(w->tc, inner);

    for (size_t i = 0; i < sub.v.n; i++)
        add_capture(w, sub.v.v[i].var, sub.v.v[i].mode, sub.v.v[i].pos);
    capture_free(&sub);
}

static void walk_expr(CapWalk *w, HirExpr *e, WalkCx cx) {
    if (!e)
        return;
    switch (e->kind) {
    case HX_LOCAL:
        add_capture(w, e->def, use_mode(w, e, cx), e->pos);
        return;
    case HX_CLOSURE:
        walk_nested(w, e);
        return;
    case HK_BORROW_CORE: {
        const HirCore *c = hir_core(e);

        walk_expr(w, e->a, c && c->u.borrow.excl ? WC_EXCL : WC_SHARED);
        return;
    }
    case HX_UNARY:
        if (e->op == UN_MUTADDR)
            walk_expr(w, e->a, WC_EXCL);
        else if (e->op == UN_ADDR)
            walk_expr(w, e->a, WC_SHARED);
        else
            walk_expr(w, e->a, WC_VALUE);
        return;
    case HX_DEREF:
    case HK_DEREF_BI:
        walk_expr(w, e->a, WC_VALUE);
        return;
    case HX_INDEX:
    case HK_INDEX_BI:
        walk_expr(w, e->a, cx == WC_VALUE ? WC_SHARED : cx);
        walk_expr(w, e->b, WC_VALUE);
        return;
    case HX_MEMBER:
    case HK_FIELD_TUPLE:
        walk_expr(w, e->a, cx == WC_VALUE ? WC_SHARED : cx);
        return;
    case HX_QUAL:
        /* `base.member` keeps its base in `a`; a bare path does not. */
        walk_expr(w, e->a, cx == WC_VALUE ? WC_SHARED : cx);
        return;
    case HX_DEF:
    case HX_TYPE:
        return;
    case HX_MATCH:
        walk_expr(w, e->a, WC_VALUE);
        for (uint32_t i = 0; i < e->narms; i++) {
            note_pat(w, e->arms[i].pat);
            walk_expr(w, e->arms[i].guard, WC_VALUE);
            walk_expr(w, e->arms[i].body, WC_VALUE);
        }
        return;
    case HX_BLOCK:
        walk_block(w, e->block);
        return;
    default:
        break;
    }
    walk_expr(w, e->a, WC_VALUE);
    walk_expr(w, e->b, WC_VALUE);
    walk_expr(w, e->c, WC_VALUE);
    walk_exprs(w, e->list.v, e->list.n);
    walk_block(w, e->block);
    for (uint32_t i = 0; i < e->narms; i++) {
        note_pat(w, e->arms[i].pat);
        walk_expr(w, e->arms[i].guard, WC_VALUE);
        walk_expr(w, e->arms[i].body, WC_VALUE);
    }
}

static void walk_block(CapWalk *w, HirBlock *b) {
    if (!b)
        return;
    for (uint32_t i = 0; i < b->stmts.n; i++)
        walk_stmt(w, b->stmts.v[i]);
    walk_expr(w, b->tail, WC_VALUE);
}

static void walk_stmt(CapWalk *w, HirStmt *st) {
    if (!st)
        return;
    switch (st->kind) {
    case HS_ITEM:
        return;
    case HS_LET:
        walk_expr(w, st->init, WC_VALUE);
        note_pat(w, st->pat);
        return;
    case HS_ASSIGN:
        walk_expr(w, st->e, WC_EXCL);
        walk_expr(w, st->init, WC_VALUE);
        return;
    case HS_FOR:
        if (st->ast && st->ast->kind == NK_FOR_IN) {
            note_decl(w, st->def);
            walk_expr(w, st->e, WC_VALUE);
        } else {
            if (st->init)
                walk_stmt(w, (HirStmt *)(void *)st->init);
            walk_expr(w, st->e, WC_VALUE);
        }
        walk_block(w, st->then);
        return;
    case HS_IF:
        walk_expr(w, st->e, WC_VALUE);
        walk_block(w, st->then);
        walk_block(w, st->els);
        return;
    default:
        walk_expr(w, st->e, WC_VALUE);
        walk_expr(w, st->init, WC_VALUE);
        walk_block(w, st->then);
        walk_block(w, st->els);
        if (st->kids)
            for (uint32_t i = 0; i < st->kids->n; i++)
                walk_stmt(w, st->kids->v[i]);
        return;
    }
}

static const char *mode_name(int mode) {
    switch (mode) {
    case HCAP_COPY: return "a copy";
    case HCAP_MOVE: return "a move";
    case HCAP_REF: return "a shared borrow";
    case HCAP_MUT: return "an exclusive borrow";
    default: return "a by-value capture";
    }
}

static bool listed_ok(int listed, CaptureMode got) {
    switch (listed) {
    case HCAP_REF:
        return got == CM_SHARED || got == CM_COPY;
    case HCAP_MUT:
        return got == CM_EXCLUSIVE;
    case HCAP_COPY:
    case HCAP_MOVE:
    case HCAP_DEFAULT:
        return got == CM_COPY || got == CM_MOVE;
    default:
        return true;
    }
}

static const char *sym_str(const Tc *tc, Sym s) {
    return tc->names ? intern_str(tc->names, s, NULL) : "?";
}

/* An explicit `use [...]` entry must name a variable the body uses and must
   agree with the use's mode.  Kind-vs-entry checks (E014/E018) are C10. */
static void check_list(CapWalk *w, HirExpr *lit) {
    for (uint32_t i = 0; i < lit->ncaps; i++) {
        HirCapture *hc = &lit->caps[i];
        Capture *c = find_cap(w->out, hc->var);

        if (!hc->var)
            continue;
        if (!c) {
            (void)tc_err(w->tc, hc->pos, E_300,
                         "capture list names '%s', but the body does not use it",
                         sym_str(w->tc, hc->var->name));
            continue;
        }
        if (!listed_ok(hc->mode, c->mode))
            (void)tc_err(w->tc, hc->pos, E_300,
                         "capture list says '%s' is captured by %s, but the body uses it by %s",
                         sym_str(w->tc, hc->var->name), mode_name(hc->mode),
                         mode_name(c->mode));
    }
}

CaptureSet capture_analyze(Tc *tc, HirExpr *lit) {
    CaptureSet cs;
    CapWalk w;

    memset(&cs, 0, sizeof cs);
    memset(&w, 0, sizeof w);
    w.tc = tc;
    w.lit = lit;
    w.out = &cs;
    if (!lit || lit->kind != HX_CLOSURE) {
        return cs;
    }
    walk_block(&w, lit->block);
    if (lit->caps_written)
        check_list(&w, lit);
    vec_free(&w.decls);
    return cs;
}

void capture_free(CaptureSet *cs) {
    if (cs)
        vec_free(&cs->v);
}
