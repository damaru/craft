#include "ct_int.h"

#include "sema/sema.h"

/* interp_expr.c: evaluate EXPR with WANT as the type the position expects, so
 * a literal in it takes that primitive type (`const B: u8 = 200 + 100` wraps in
 * u8, `return 2147483647 + 1` from an `-> i64` body is 2147483648).  Declared
 * here rather than in ct_int.h: it is the interpreter's own entry point and no
 * other translation unit evaluates an expression of the body. */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);

static bool truthy(const CtVal *v) {
    return v && v->k == CV_BOOL && v->as.b;
}

/* The declared result type of the `fn @`/`fn` body being interpreted, if it
 * has one: the expectation a `return` value is read with. */
static const HirTy *ct_fn_ret(CtCtx *cx) {
    return cx->fn && cx->fn->as.fn.ret ? cx->fn->as.fn.ret : NULL;
}

/* Q152: a `quote` met while this block runs is written at THIS block, so the
 * innermost body scope is the definition site its literal names resolve in.
 * It is kept on the context for HX_QUOTE to pick up. */
int ct_eval_block_ct(CtCtx *cx, const HirBlock *b) {
    HirScope *saved;
    int rc = 0;

    if (!b)
        return 0;
    saved = cx->block;
    if (b->scope)
        cx->block = b->scope;
    for (uint32_t i = 0; i < b->stmts.n; i++) {
        if (ct_eval_stmt_ct(cx, b->stmts.v[i])) {
            rc = 1;
            break;
        }
        if (cx->returned || cx->broke || cx->continued)
            break;
    }
    cx->block = saved;
    return rc;
}

/* A `fn @` body is interpreted, never typed, so nothing else ever walks its
 * `let`/`const` declarations and the binder defs reach meta.type_of with no
 * declared type: `const y: i32 = 5; meta.type_of(y)` reported
 * `E399: 'y' has no type yet`.  The statement's built `st->ty` is the type the
 * typer would record on the binder (`let_pat.c` does exactly this), so record
 * it here, when the declaration runs, for every binder the pattern introduces.
 * A declaration with no annotation (`st->ty` NULL) stays untyped and is
 * inferred as before. */
static void record_declared_ty(HirPat *p, HirTy *ty) {
    if (!p || !ty)
        return;
    if (p->def && p->def->kind == DK_LOCAL && !p->def->as.local.ty)
        p->def->as.local.ty = ty;
    for (uint32_t i = 0; i < p->n; i++)
        record_declared_ty(p->kids[i], ty);
}

int ct_eval_stmt_ct(CtCtx *cx, const HirStmt *st) {
    const CtVal *v = NULL;

    if (!st)
        return 0;
    if (ct_step(cx, st->pos))
        return 1;
    switch (st->kind) {
    case HS_LET:
        if (st->init && ct_eval_expr_want(cx, st->init, st->ty, &v))
            return 1;
        /* The initialiser may be a block expression whose `return` ended the
         * call (`var x: i32 = { return 1; };`): bind nothing and let the
         * enclosing block see the flag. */
        if (cx->returned || cx->broke || cx->continued)
            return 0;
        record_declared_ty(st->pat, st->ty);
        return ct_bind_pat(cx, st->pat, v);
    case HS_ASSIGN: {
        const CtVal *rhs = NULL;

        if (ct_eval_expr_ct(cx, st->init, &rhs))
            return 1;
        if (cx->returned || cx->broke || cx->continued)
            return 0;
        if (st->e && st->e->def) {
            for (uint32_t i = cx->nbinds; i > 0; i--)
                if (cx->binds[i - 1].def == st->e->def) {
                    cx->binds[i - 1].val = rhs;
                    return 0;
                }
        }
        sema_diag(cx->sema, SEV_ERROR, 511, st->pos, 0, "assignment to a non compile-time place");
        cx->trapping = true;
        return 1;
    }
    case HS_EXPR:
        return st->e ? ct_eval_expr_ct(cx, st->e, &v) : 0;
    case HS_RETURN:
        if (st->e && ct_eval_expr_want(cx, st->e, ct_fn_ret(cx), &v))
            return 1;
        cx->ret = v;
        cx->returned = true;
        return 0;
    case HS_IF: {
        uint32_t mark = ct_bind_mark(cx);
        int rc;

        if (ct_eval_expr_ct(cx, st->e, &v)) {
            ct_bind_release(cx, mark);
            return 1;
        }
        if (!v || v->k != CV_BOOL) {
            sema_diag(cx->sema, SEV_ERROR, 602, st->pos, 0, "an if condition must be bool");
            cx->trapping = true;
            ct_bind_release(cx, mark);
            return 1;
        }
        rc = ct_eval_block_ct(cx, v->as.b ? st->then : st->els);
        ct_bind_release(cx, mark);
        return rc;
    }
    case HS_WHILE: {
        uint32_t mark = ct_bind_mark(cx);

        for (;;) {
            if (ct_step(cx, st->pos)) {
                ct_bind_release(cx, mark);
                return 1;
            }
            if (ct_eval_expr_ct(cx, st->e, &v)) {
                ct_bind_release(cx, mark);
                return 1;
            }
            if (!truthy(v))
                break;
            (void)ct_eval_block_ct(cx, st->then);
            if (cx->broke) { cx->broke = false; break; }
            if (cx->continued) { cx->continued = false; continue; }
            if (cx->returned) { ct_bind_release(cx, mark); return 0; }
        }
        ct_bind_release(cx, mark);
        return 0;
    }
    case HS_FOR: {
        uint32_t mark = ct_bind_mark(cx);
        const CtVal *iter = NULL;

        if (ct_eval_expr_ct(cx, st->e, &iter)) {
            ct_bind_release(cx, mark);
            return 1;
        }
        if (iter && iter->k == CV_ARRAY) {
            for (size_t i = 0; i < iter->as.arr.n; i++) {
                if (st->pat)
                    (void)ct_bind_pat(cx, st->pat, &iter->as.arr.v[i]);
                (void)ct_eval_block_ct(cx, st->then);
                if (cx->broke) { cx->broke = false; break; }
                if (cx->continued) cx->continued = false;
            }
        } else if (iter && iter->k == CV_INT && iter->bits == 0) {
            /* a range value: low in as.i, high in as.u (interp of NK_RANGE) */
            int64_t lo = iter->as.i, hi = (int64_t)iter->as.u;

            for (int64_t k = lo; k < hi; k++) {
                if (ct_step(cx, st->pos)) {
                    ct_bind_release(cx, mark);
                    return 1;
                }
                if (st->pat)
                    (void)ct_bind_pat(cx, st->pat, ctv_int(cx, k, 32, true));
                (void)ct_eval_block_ct(cx, st->then);
                if (cx->broke) { cx->broke = false; break; }
                if (cx->continued) cx->continued = false;
            }
        }
        ct_bind_release(cx, mark);
        return 0;
    }
    case HS_BREAK: cx->broke = true; return 0;
    case HS_CONTINUE: cx->continued = true; return 0;
    case HS_BLOCK: {
        uint32_t mark = ct_bind_mark(cx);
        int rc = ct_eval_block_ct(cx, st->then);

        ct_bind_release(cx, mark);
        return rc;
    }
    case HS_WHEN_CT:
        sema_diag(cx->sema, SEV_ERROR, 511, st->pos, 0,
                  "a compile-time 'when' inside a fn @ needs the expansion pass");
        cx->trapping = true;
        return 1;
    default:
        sema_diag(cx->sema, SEV_ERROR, 601, st->pos, 0,
                  "statement kind %u is not supported in compile-time code yet", st->kind);
        cx->trapping = true;
        return 1;
    }
}
