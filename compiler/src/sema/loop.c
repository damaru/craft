#include "sema/tc.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"

/* M3b B23: `while`, C-style `for` and `for x in ...`, and the jumps
   `break`/`continue` (§8.5).  Both loops are statements and produce `void`.
   The condition is `bool` (E300).  The body is checked with one more loop
   depth so a jump inside it is legal; an unlabelled jump outside every loop is
   E300.

   HIR gaps this task cannot close without editing hir_build_stmt.c:
     - NK_FOR_C drops the step (`n->c`); only init, condition and body reach
       the typer.
     - NK_FOR_IN drops the binder (`n->name`) and keeps only the iterable; a
       range iterable arrives as HX_OTHER, which this checker leaves alone.
     - NK_BREAK/NK_CONTINUE drop the label (`n->name`), so `st->def` is NULL
       for source labels; a label that does arrive (e.g. from
       hir_mk_loop_break) is accepted without a target check, because Tc has
       no label stack.
   A loop with a literal `true` condition and no reachable `break` diverges;
   the result is marked in st->flags2 with M3's private bit, but no consumer
   reads it yet (stmt.c's block-divergence query predates loop typing). */

#define F2_LOOP_DIVERGES (1u << 31)     /* HirStmt.flags2, owned by M3 */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static void cond_check(Tc *tc, HirExpr *e, const char *what) {
    const Type *t = ty_prune(check_expr(tc, e, NULL));

    if (!t || has_err(t))
        return;
    if (!ty_is_prim(t, P_BOOL))
        (void)tc_err(tc, e->pos, E_300, "%s condition must be bool", what);
}

static void check_body(Tc *tc, HirBlock *b) {
    tc->loop_depth++;
    (void)check_block(tc, b, NULL);
    tc->loop_depth--;
}

/* ---- divergence ---- */

static bool block_breaks(const HirBlock *b);

static bool stmt_breaks(const HirStmt *st) {
    if (!st)
        return false;
    if (st->kind == HS_BREAK)
        return true;
    /* A break in a nested loop belongs to that loop, not to the outer one. */
    if (st->kind == HS_WHILE || st->kind == HS_FOR)
        return false;
    if (block_breaks(st->then) || block_breaks(st->els))
        return true;
    if (st->kids)
        for (uint32_t i = 0; i < st->kids->n; i++)
            if (stmt_breaks(st->kids->v[i]))
                return true;
    return false;
}

static bool block_breaks(const HirBlock *b) {
    if (!b)
        return false;
    for (uint32_t i = 0; i < b->stmts.n; i++)
        if (stmt_breaks(b->stmts.v[i]))
            return true;
    return false;
}

static bool cond_true(const HirExpr *e) {
    return e && e->kind == HX_BOOL && e->lit.u.b;
}

/* ---- while ---- */

const Type *check_while(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;

    if (!st->e) {
        (void)tc_err(tc, st->pos, E_399, "while without a condition");
    } else {
        cond_check(tc, st->e, "while");
        if (cond_true(st->e) && !block_breaks(st->then))
            st->flags2 |= F2_LOOP_DIVERGES;
    }

    check_body(tc, st->then);
    return void_ty(tc);
}

/* ---- for ---- */

static void check_for_in(Tc *tc, HirStmt *st) {
    const Type *it = NULL;

    /* A range iterable is still HX_OTHER (unregistered AST form), so it is not
       asked of the extension registry; its element type is i32. The node still
       has to carry a type or the verifier aborts on it. */
    if (st->e && st->e->kind != HX_OTHER)
        it = check_expr(tc, st->e, NULL);
    if (st->e && st->e->kind == HX_OTHER && tc->tctx)
        st->e->ty = ty_prim(tc->tctx, P_I32);
    if (st->def) {
        const Type *elem = NULL;

        it = it ? ty_prune(it) : NULL;
        if (!st->e || st->e->kind == HX_OTHER)
            elem = tc->tctx ? ty_prim(tc->tctx, P_I32) : NULL;
        else if (it && (it->kind == TY_ARRAY || it->kind == TY_SLICE ||
                        it->kind == TY_SLICE_MUT))
            elem = it->elem;
        st->def->ty = elem ? elem : (tc->tctx ? ty_err(tc->tctx) : NULL);
    }
}

const Type *check_for(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    if (!tc || !st)
        return NULL;

    if (st->ast && st->ast->kind == NK_FOR_IN) {
        check_for_in(tc, st);
    } else {
        /* The init is built from an NK_LET/NK_ASSIGN statement and stored in
           HirStmt.init as that HIR statement; the step is not in HIR.  An
           absent condition is `true`. */
        tc_scope_push(tc);
        if (st->init)
            (void)check_stmt(tc, (HirStmt *)(void *)st->init, NULL);
        if (st->e)
            cond_check(tc, st->e, "for");
        if ((!st->e || cond_true(st->e)) && !block_breaks(st->then))
            st->flags2 |= F2_LOOP_DIVERGES;
    }

    check_body(tc, st->then);
    if (!(st->ast && st->ast->kind == NK_FOR_IN))
        tc_scope_pop(tc);
    return void_ty(tc);
}

/* ---- break / continue ---- */

static const Type *jump(Tc *tc, HirStmt *st, const char *word) {
    if (!st->def) {
        if (tc->loop_depth == 0)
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
