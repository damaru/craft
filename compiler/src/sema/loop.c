#include "sema/tc.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sugar.h"
#include "syntax/ast.h"

/* M3b B23: `while`, C-style `for` and `for x in ...`, and the jumps
   `break`/`continue` (§8.5).  Both loops are statements and produce `void`.
   The condition is `bool` (E300).  The body is checked with one more loop
   depth so a jump inside it is legal; an unlabelled jump outside every loop is
   E300.

   HIR gaps this task cannot close without editing hir_build_stmt.c:
     - NK_FOR_C drops the step (`n->c`); only init, condition and body reach
       the typer.
     - NK_FOR_IN keeps its binder but drops the range's identity from the
       extension registry; sugar_for.c resolves the iterable by its AST form.
     - NK_BREAK/NK_CONTINUE drop the label (`n->name`), so `st->def` is NULL
       for source labels; a label that does arrive (e.g. from
       hir_mk_loop_break) is accepted without a target check, because Tc has
       no label stack.
   A loop with the literal `true` condition and no `break` that targets it
   has no exit edge (spec/borrow-checker.md §10.3); tc_loop_diverges answers
   that for the block-divergence predicates of stmt.c, ctl_if.c, match.c and
   sugar_or.c. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static void cond_check(Tc *tc, HirExpr **ep, const char *what) {
    HirExpr *e = ep ? *ep : NULL;
    const Type *t;

    if (!e)
        return;
    t = ty_prune(check_expr(tc, e, NULL));
    if (!t || has_err(t))
        return;
    if (!ty_is_prim(t, P_BOOL) && tc->dyn && tc->dyn->truthy) {
        HirExpr *nc = tc->dyn->truthy(tc->dyn->self, tc, e);

        if (nc) {
            *ep = nc;
            e = nc;
            t = ty_prune(nc->ty);
        }
    }
    if (!ty_is_prim(t, P_BOOL))
        /* Positioned on the condition, which has already returned from
           check_expr and so carries its own expansion stamp (ISS-148). */
        (void)tc_err_child(tc, e->hyg, e->pos, E_300,
                           "%s condition must be bool", what);
}

static void check_body(Tc *tc, HirBlock *b) {
    tc->loop_depth++;
    (void)check_block(tc, b, NULL);
    tc->loop_depth--;
}

/* ---- divergence ---- */

static bool cond_true(const HirExpr *e) {
    return e && e->kind == HX_BOOL && e->lit.u.b;
}

/* spec/borrow-checker.md §10.3: "A `while` with the literal condition `true`
   and no `break` that targets it has no exit edge."  §6.3 relies on the same
   fact for a `diverges` function.  §8.2's block rule ("a block whose every
   path ends in `return`, `break`, `continue`, or a diverging call may stand
   in value position without a tail") is about paths that reach the end of
   the block: with no exit edge, such a loop as the last statement has no
   path that reaches the end (ISS-197).  A `for` with no condition, or the
   literal `true`, is the same shape (§8.5: an absent condition is `true`).

   "targets it" is the difficulty.  An unlabelled `break` leaves the
   innermost enclosing loop, so inside a nested loop it binds to the inner
   one; a labelled `break L;` leaves whichever loop carries label L, even
   from inside a nested loop.  A loop does not store its own label
   (NK_LABEL builds an HS_LABEL wrapper whose `then` block holds the loop),
   so this resolver follows the label chain and collects every label on it.
   A `continue` does not leave the loop and is not counted.

   Called for an HS_WHILE, HS_FOR or HS_LABEL statement.  Returns 1 for a
   loop with no exit edge, 0 for a loop that has one, and -1 when the label
   chain (if any) does not end in a loop, so a caller looking through a
   label for a non-loop can fall back to its own rule. */

typedef struct BreakScan {
    const HirDef *const *labels;    /* labels of the loop under test */
    uint32_t nlabels;
    bool found;                     /* a break that targets it exists */
} BreakScan;

static bool break_names_loop(const BreakScan *s, const HirDef *lab) {
    uint32_t i;

    if (!lab)
        return false;
    for (i = 0; i < s->nlabels; i++)
        if (s->labels[i] == lab)
            return true;
    return false;
}

static void bscan_stmt(BreakScan *s, const HirStmt *st, bool nested);
static void bscan_expr(BreakScan *s, const HirExpr *e, bool nested);

static void bscan_block(BreakScan *s, const HirBlock *b, bool nested) {
    uint32_t i;

    if (!b || s->found)
        return;
    for (i = 0; i < b->stmts.n && !s->found; i++)
        bscan_stmt(s, b->stmts.v[i], nested);
    bscan_expr(s, b->tail, nested);
}

static void bscan_stmt(BreakScan *s, const HirStmt *st, bool nested) {
    uint32_t i;

    if (!st || s->found)
        return;
    if (st->kind == HS_BREAK) {
        /* A labelled break targets the loop that carries the label; an
           unlabelled one targets the innermost enclosing loop, which is the
           tested one only when no nested loop has been entered. */
        if (st->def)
            s->found = break_names_loop(s, st->def);
        else if (!nested)
            s->found = true;
        return;
    }
    if (st->kind == HS_WHILE || st->kind == HS_FOR) {
        /* Nested loop: an unlabelled break inside belongs to it. */
        bscan_expr(s, st->e, true);
        if (st->kind == HS_FOR && !(st->ast && st->ast->kind == NK_FOR_IN)) {
            bscan_stmt(s, (const HirStmt *)(const void *)st->init, true);
            bscan_stmt(s, st->step, true);
        }
        bscan_block(s, st->then, true);
        for (i = 0; st->kids && i < st->kids->n && !s->found; i++)
            bscan_stmt(s, st->kids->v[i], true);
        return;
    }
    /* HS_FOR's init is a HirStmt and was handled above; everywhere else
       init is an expression (a `let` initializer or an assignment). */
    bscan_expr(s, st->init, nested);
    bscan_expr(s, st->e, nested);
    bscan_block(s, st->then, nested);
    bscan_block(s, st->els, nested);
    for (i = 0; st->kids && i < st->kids->n && !s->found; i++)
        bscan_stmt(s, st->kids->v[i], nested);
}

static void bscan_expr(BreakScan *s, const HirExpr *e, bool nested) {
    const HirCore *c;
    uint32_t i;

    if (!e || s->found)
        return;
    /* A closure body is another function's scope: a break there is outside
       every loop (and already reported E300), so it does not exit this one. */
    if (e->kind == HX_CLOSURE)
        return;
    bscan_expr(s, e->a, nested);
    bscan_expr(s, e->b, nested);
    bscan_expr(s, e->c, nested);
    for (i = 0; i < e->list.n && !s->found; i++)
        bscan_expr(s, e->list.v[i], nested);
    bscan_block(s, e->block, nested);
    for (i = 0; i < e->narms && !s->found; i++) {
        bscan_expr(s, e->arms[i].guard, nested);
        bscan_expr(s, e->arms[i].body, nested);
    }
    c = hir_core(e);
    if (!c || s->found)
        return;
    switch (c->kind) {
    case HK_REQCALL:
        for (i = 0; i < c->u.reqcall.args.n && !s->found; i++)
            bscan_expr(s, c->u.reqcall.args.v[i], nested);
        break;
    case HK_INDEX_BI:
        bscan_expr(s, c->u.index.key, nested);
        break;
    case HK_VIEW:
        bscan_expr(s, c->u.view.lo, nested);
        bscan_expr(s, c->u.view.hi, nested);
        break;
    default:
        break;
    }
}

int tc_loop_diverges(const HirStmt *st, const HirDef *label) {
    const HirDef *labels[8];
    uint32_t n = 0;
    BreakScan s;

    if (!st)
        return -1;
    if (label && n < 8)
        labels[n++] = label;
    while (st && st->kind == HS_LABEL) {
        if (st->def && n < 8)
            labels[n++] = st->def;
        st = (st->then && st->then->stmts.n == 1) ? st->then->stmts.v[0] : NULL;
    }
    if (!st)
        return -1;
    if (st->kind == HS_WHILE) {
        if (!cond_true(st->e))
            return 0;
    } else if (st->kind == HS_FOR) {
        if (st->ast && st->ast->kind == NK_FOR_IN)
            return 0;                  /* the iterator rewrite has a break */
        if (st->e && !cond_true(st->e))
            return 0;
    } else {
        return -1;
    }
    s.labels = labels;
    s.nlabels = n;
    s.found = false;
    if (st->kind == HS_FOR) {
        bscan_stmt(&s, (const HirStmt *)(const void *)st->init, false);
        bscan_stmt(&s, st->step, false);
    }
    bscan_block(&s, st->then, false);
    return s.found ? 0 : 1;
}

/* ---- while ---- */

const Type *check_while(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;

    if (!st->e) {
        (void)tc_err(tc, st->pos, E_399, "while without a condition");
    } else {
        cond_check(tc, &st->e, "while");
    }

    check_body(tc, st->then);
    return void_ty(tc);
}

/* ---- for ---- */

/* `for x in e` is resolved by D12's sugar_for.c: the built-in range, array,
   slice and str forms, then the Iterator/IntoIter query of Q185.  The
   binder and the iterable are typed there; the body follows in check_for. */

const Type *check_for(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;

    if (st->ast && st->ast->kind == NK_FOR_IN) {
        (void)check_for_iter(tc, st, NULL);
    } else {
        /* The init and step are built from NK_LET/NK_ASSIGN statements and
           stored in HirStmt.init and .step; the body follows.  An absent
           condition is `true`. */
        tc_scope_push(tc);
        if (st->init)
            (void)check_stmt(tc, (HirStmt *)(void *)st->init, NULL);
        if (st->e)
            cond_check(tc, &st->e, "for");
        if (st->step)
            (void)check_stmt(tc, st->step, NULL);
    }

    check_body(tc, st->then);
    if (!(st->ast && st->ast->kind == NK_FOR_IN))
        tc_scope_pop(tc);
    return void_ty(tc);
}

/* ---- break / continue ---- */

static const Type *jump(Tc *tc, HirStmt *st, const char *word) {
    if (!st->def) {
        if (st->ast && st->ast->name)
            (void)tc_err(tc, st->pos, E_300, "'%s' names an unknown label", word);
        else if (tc->loop_depth == 0)
            (void)tc_err(tc, st->pos, E_300, "'%s' outside a loop", word);
    } else if (st->def->kind != DK_LABEL) {
        (void)tc_err(tc, st->pos, E_300,
                     "'%s' names something that is not a label", word);
    }
    return void_ty(tc);
}

const Type *check_break(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;
    return jump(tc, st, "break");
}

const Type *check_continue(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;
    return jump(tc, st, "continue");
}
