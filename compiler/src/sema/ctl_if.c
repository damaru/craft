#include "sema/tc.h"
#include "sema/tc_chain.h"

#include <string.h>

#include "base/codes.h"

/* `if` in expression position (§8.1, §8.2, Q83/Q161).
   The condition is `bool` (E300). Both branches are checked with the
   expected type, then unified. There is no bottom type (Q149), so a branch
   that cannot fall through is recognised syntactically and imposes no
   equality obligation on the other branch. An `if` without `else` is a
   statement: it produces `void` and needs no value context. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *void_ty(Tc *tc) {
    return ty_prim(tc->tctx, P_VOID);
}

static bool block_diverges(Tc *tc, const HirBlock *b);
static bool expr_diverges(Tc *tc, const HirExpr *e);

/* Whether a call never returns. tc_expr_diverges is the shared answer
   (§8.2: `trap`, `unreachable`, `longjmp` and a `diverges` function); a local
   copy here used to read only e->def and to insist on DK_FN, so it missed a
   builtin whose definition sits on the callee (e->a->def) and reported a
   diverging branch as `void`, which then failed the branch join. */
static bool call_diverges(Tc *tc, const HirExpr *e) {
    return tc_expr_diverges(tc, e);
}

/* loop.c's answer for a loop or a label chain around one (§10.3). */
int tc_loop_diverges(const HirStmt *st, const HirDef *label);

static bool stmt_diverges(Tc *tc, const HirStmt *st) {
    if (!st)
        return false;
    switch (st->kind) {
    case HS_RETURN:
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_GOTO:
        return true;
    case HS_ASM:
        return st->asm_s && (st->asm_s->opts & ASM_OPT_NORETURN) != 0;
    case HS_EXPR:
        return expr_diverges(tc, st->e);
    case HS_IF:
        return st->els && block_diverges(tc, st->then) &&
               block_diverges(tc, st->els);
    case HS_BLOCK:
    case HS_UNSAFE:
        return block_diverges(tc, st->then);
    case HS_LABEL: {
        int d = tc_loop_diverges(st, NULL);

        return d >= 0 ? d != 0 : block_diverges(tc, st->then);
    }
    case HS_WHILE:
    case HS_FOR:
        return tc_loop_diverges(st, NULL) > 0;
    case HS_MATCH:
        /* hir_build_stmt keeps the match expression in st->e. */
        return expr_diverges(tc, st->e);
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
    switch (e->kind) {
    case HX_BLOCK:
        return block_diverges(tc, e->block);
    case HX_IF:
        return e->c && expr_diverges(tc, e->b) && expr_diverges(tc, e->c);
    case HX_CALL:
        return call_diverges(tc, e);
    case HX_MATCH: {
        /* Every arm must divert, and there must be at least one; a match with
           no arms cannot be typed anyway. */
        uint32_t i;
        if (!e->arms || e->narms == 0)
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

/* Branch values are ordinary values; pass the expected type down so a literal
   takes it, then join the two results. A branch that cannot fall through is
   dropped from the join (Q149: no bottom type, no equality obligation). */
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
        if (tc_unify(tc, a, b, (InferOrigin){ at, "if branch" }))
            return ty_prune(b);
        return ty_err(tc->tctx);
    }
    return tc_err(tc, at, E_300, "if branches have different types");
}

const Type *check_if(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *cond, *t1, *t2, *res;
    Expect bex;
    bool d1, d2;

    if (!e)
        return NULL;
    if (!e->a)
        return tc_err(tc, e->pos, E_399, "if without a condition");

    cond = check_expr(tc, e->a, NULL);
    cond = ty_prune(cond);
    if (has_err(cond)) {
        e->ty = cond;
        return cond;
    }
    if (!ty_is_prim(cond, P_BOOL) && tc->dyn && tc->dyn->truthy) {
        HirExpr *nc = tc->dyn->truthy(tc->dyn->self, tc, e->a);

        if (nc) {
            e->a = nc;
            cond = ty_prune(nc->ty);
        }
    }
    if (!ty_is_prim(cond, P_BOOL)) {
        e->ty = ty_err(tc->tctx);
        /* Positioned on the condition, which has already returned from
           check_expr and so carries its own expansion stamp. */
        return tc_err_child(tc, e->a->hyg, e->a->pos, E_300,
                            "if condition must be bool");
    }

    /* No `else`: statement form. It has no value, so a value context is an
       error; statement contexts pass no expectation. */
    if (!e->c) {
        Expect stx = { NULL, CX_VALUE };

        (void)check_expr(tc, e->b, &stx);
        if (ex && ex->ty && !has_err(ex->ty) &&
            !ty_is_prim(ty_prune(ex->ty), P_VOID)) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_300,
                          "an if in value position needs an else branch");
        }
        e->ty = void_ty(tc);
        return e->ty;
    }

    bex.ty = ex ? ex->ty : NULL;
    bex.cx = CX_VALUE;

    t1 = ty_prune(check_expr(tc, e->b, ex ? &bex : NULL));
    d1 = expr_diverges(tc, e->b);
    if (!t1) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "if branch has no type");
    }
    if (has_err(t1)) {
        t2 = ty_prune(check_expr(tc, e->c, ex ? &bex : NULL));
        e->ty = t1;
        return t1;
    }

    if (!ex && !d1 && !ty_is_prim(t1, P_VOID)) {
        Expect bx = { t1, CX_VALUE };

        t2 = ty_prune(check_expr(tc, e->c, &bx));
    } else {
        t2 = ty_prune(check_expr(tc, e->c, ex ? &bex : NULL));
    }
    d2 = expr_diverges(tc, e->c);

    if (!t2) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "if branch has no type");
    }
    if (has_err(t2)) {
        e->ty = t2;
        return t2;
    }

    if (d1 && d2)
        res = (ex && ex->ty && !has_err(ex->ty)) ? ex->ty : void_ty(tc);
    else if (d1)
        res = t2;
    else if (d2)
        res = t1;
    else
        res = join(tc, t1, t2, e->pos);

    if (!has_err(res) && ex && ex->ty)
        res = join(tc, res, ex->ty, e->pos);

    e->ty = res;
    return res;
}
