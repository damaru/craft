#include <stdint.h>
#include <string.h>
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

/* The declared result type of the `comptime fn`/`fn` body being interpreted, if it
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

/* A `comptime fn` body is interpreted, never typed, so nothing else ever walks its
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
    if (p->kind == HP_BIND) {
        if (p->def && p->def->kind == DK_LOCAL && !p->def->as.local.ty)
            p->def->as.local.ty = ty;
        return;
    }
    if (p->kind == HP_TUPLE && ty->kind == HT_TUPLE) {
        for (uint32_t i = 0; i < p->n && i < ty->args.n; i++)
            record_declared_ty(p->kids[i], ty->args.v[i]);
        return;
    }
    if (p->kind == HP_STRUCT && ty->kind == HT_NAME && ty->def
        && ty->def->kind == DK_STRUCT && p->fnames) {
        for (uint32_t i = 0; i < p->n; i++) {
            for (uint32_t f = 0; f < ty->def->as.agg.fields.n; f++) {
                HirDef *fd = ty->def->as.agg.fields.v[f];

                if (fd && fd->name == p->fnames[i]) {
                    record_declared_ty(p->kids[i], fd->as.field.ty);
                    break;
                }
            }
        }
    }
}

/* Bind the loop variable of a `for` to V.  `for i in e` has no pattern: the
 * binder is st->def, a DK_LOCAL declared in the scope enclosing the body
 * (hir_build_stmt's NK_FOR_IN), so the `if (st->pat)` guard bound nothing and
 * a body could not read its own loop variable ("E511: 'i' has no compile-time
 * value").  SLOT is the binding mark taken before the loop, so later
 * iterations overwrite that one entry instead of growing the binding stack. */
static void bind_for_var(CtCtx *cx, const HirStmt *st, uint32_t slot, const CtVal *v) {
    if (st->pat) {
        (void)ct_bind_pat(cx, st->pat, v);
        return;
    }
    if (!st->def)
        return;
    if (slot < cx->nbinds && cx->binds[slot].def == st->def)
        cx->binds[slot].val = v;
    else
        ct_bind(cx, st->def, v);
}

/* `for i in lo..hi` / `for i in lo..=hi` in a compile-time body: the iterable
 * is the range node, so its bounds are read from the node's own operands.  The
 * old path expected a CV_INT "range value" with the low bound in `as.i` and the
 * high bound in `as.u` -- the same union slot, so the second write overwrote
 * the first, and no code ever produced such a value: a range loop in a `comptime fn`
 * body failed with "expression kind 36 is not supported in compile-time code
 * yet".  Each iteration charges fuel (a 10^7-iteration loop must hit E600, not
 * hang) and a `return` in the body ends the call. */
static int range_loop(CtCtx *cx, const HirStmt *st, uint32_t mark) {
    const CtVal *lo = NULL, *hi = NULL;
    const HirExpr *r = st->e;
    bool incl = r->ast && (r->ast->flags & NF_INCL);
    int bits;
    bool sgn;
    int64_t k, end;
    uint32_t slot = cx->nbinds;

    if (!r->a || !r->b) {
        sema_diag(cx->sema, SEV_ERROR, 601, st->pos, 0, "a for-range needs both bounds");
        cx->trapping = true;
        ct_bind_release(cx, mark);
        return 1;
    }
    if (ct_eval_expr_ct(cx, r->a, &lo) || ct_eval_expr_ct(cx, r->b, &hi)) {
        ct_bind_release(cx, mark);
        return 1;
    }
    if (!lo || !hi || lo->k != CV_INT || hi->k != CV_INT) {
        ct_trap(cx, 601, st->pos, "range bounds must be integers");
        ct_bind_release(cx, mark);
        return 1;
    }
    /* The counter has the LOW bound's type, which is the type the checker
     * unified both bounds and the loop variable to. */
    bits = lo->bits >= 1 && lo->bits <= 64 ? lo->bits : 64;
    sgn = lo->sgn;
    end = hi->as.i;
    for (k = lo->as.i;; k++) {
        if (incl ? k > end : k >= end)
            break;
        if (ct_step(cx, st->pos)) {
            ct_bind_release(cx, mark);
            return 1;
        }
        bind_for_var(cx, st, slot, ctv_int(cx, k, bits, sgn));
        (void)ct_eval_block_ct(cx, st->then);
        if (cx->broke) { cx->broke = false; break; }
        if (cx->continued) { cx->continued = false; continue; }
        if (cx->returned) { ct_bind_release(cx, mark); return 0; }
        if (k == INT64_MAX)
            break;                   /* the next increment would overflow */
    }
    ct_bind_release(cx, mark);
    return 0;
}

int ct_eval_stmt_ct(CtCtx *cx, const HirStmt *st) {
    const CtVal *v = NULL;

    if (!st)
        return 0;
    if (ct_step(cx, st->pos))
        return 1;
    switch (st->kind) {
    case HS_LET:
        if (st->init) {
            if (ct_eval_expr_want(cx, st->init, st->ty, &v))
                return 1;
        } else if (st->ty && st->ty->kind == HT_ARRAY && st->ty->len) {
            /* An uninitialized array local in a comptime body: bind an array
               of length N with placeholder elements so element assignments
               (`stmts[i] = ...`) have a comptime place to write. */
            const CtVal *lv = NULL;
            CtVal *arr;
            CtVal *elems;
            uint64_t want;
            uint64_t left;
            size_t n, i;

            if (ct_eval_expr_ct(cx, st->ty->len, &lv))
                return 1;
            if (cx->returned || cx->broke || cx->continued)
                return 0;
            if (!lv || lv->k != CV_INT || lv->as.i < 0) {
                ct_trap(cx, 601, st->pos, "an array length must be a non-negative integer");
                return 1;
            }
            want = (uint64_t)lv->as.i;
            left = cx->budget ? (cx->steps < cx->budget ? cx->budget - cx->steps : 0)
                              : 1000000u;
            if (want > (uint64_t)(SIZE_MAX / sizeof *elems) || want > left) {
                if (cx->budget) {
                    cx->steps = cx->budget;
                    (void)ct_step(cx, st->pos);
                } else {
                    sema_diag(cx->sema, SEV_ERROR, 600, st->pos, 0,
                              "compile-time array local is too large (%llu elements)",
                              (unsigned long long)want);
                    cx->trapping = true;
                }
                return 1;
            }
            n = (size_t)want;
            arr = ctv_new(cx, CV_ARRAY);
            elems = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *elems);
            memset(elems, 0, n * sizeof *elems);
            for (i = 0; i < n; i++) {
                if (ct_step(cx, st->pos))
                    return 1;
                elems[i].k = CV_VOID;
            }
            arr->as.arr.v = elems;
            arr->as.arr.n = n;
            v = arr;
        }
        /* The initialiser may be a block expression whose `return` ended the
         * call (`var x: i32 = { return 1; };`): bind nothing and let the
         * enclosing block see the flag. */
        if (cx->returned || cx->broke || cx->continued)
            return 0;
        record_declared_ty(st->pat, st->ty);
        return ct_bind_pat(cx, st->pat, v);
    case HS_ASSIGN: {
        /* The place may be a name (`x = v`, `x += v`) or an element of an
         * array/slice/tuple place (`xs[i] = v`, ISS-661): the old code only
         * accepted the first, so `var xs: [4]u32 = [1,2,3,4]; xs[2] = 9;`
         * failed E511 although the interpreter had already bound and read
         * `xs` correctly.  Walk the place to its root binding, keeping the
         * element path; store into a deep copy of the root value (values are
         * shared arena objects, so the copy keeps the assignment local to
         * this binding) and rebind the root.  A compound op reads the
         * current element first, exactly as `x += v` does for a name. */
        HirExpr *path[32];
        uint32_t npath = 0;
        HirExpr *cur = st->e;
        const CtVal *rhs = NULL, *root = NULL;
        CtVal *copy, *slot;
        uint32_t slotidx = 0;
        bool found = false;

        while (cur && (cur->kind == HX_INDEX || cur->kind == HX_MEMBER ||
                       cur->kind == HX_SLICEOP)) {
            if (npath >= 32)
                break;
            path[npath++] = cur;
            cur = cur->a;
        }
        if (!cur || !cur->def)
            goto assign_fail;
        for (uint32_t i = cx->nbinds; i > 0; i--)
            if (cx->binds[i - 1].def == cur->def) {
                root = cx->binds[i - 1].val;
                slotidx = i - 1;
                found = true;
                break;
            }
        if (!found || !root)
            goto assign_fail;
        if (ct_eval_expr_ct(cx, st->init, &rhs))
            return 1;
        if (cx->returned || cx->broke || cx->continued)
            return 0;
        if (st->op != AS_SET && st->op) {
            uint32_t bop;
            const CtVal *argv = rhs, *curval = NULL;
            CtVal *joined = NULL;

            switch (st->op) {
            case AS_ADD: bop = BIN_ADD; break;
            case AS_SUB: bop = BIN_SUB; break;
            case AS_MUL: bop = BIN_MUL; break;
            case AS_DIV: bop = BIN_DIV; break;
            case AS_REM: bop = BIN_REM; break;
            case AS_AND: bop = BIN_BITAND; break;
            case AS_OR: bop = BIN_BITOR; break;
            case AS_XOR: bop = BIN_BITXOR; break;
            case AS_SHL: bop = BIN_SHL; break;
            case AS_SHR: bop = BIN_SHR; break;
            default: goto assign_fail;
            }
            /* argv already holds the right-hand side, evaluated once above;
             * only the place's current value is still to read. */
            if (ct_eval_expr_ct(cx, st->e, &curval))
                return 1;
            if (cx->returned || cx->broke || cx->continued)
                return 0;
            if (ct_arith_bin(cx, bop, curval, argv, st->pos, &joined))
                return 1;
            rhs = joined;
        }
        copy = ctv_copy(cx, root);
        slot = copy;
        for (uint32_t p = npath; p > 0; p--) {
            HirExpr *pe = path[p - 1];

            if (pe->kind == HX_INDEX) {
                const CtVal *iv = NULL;
                int64_t k;

                if (ct_eval_expr_ct(cx, pe->b, &iv))
                    return 1;
                if (!iv || iv->k != CV_INT || iv->as.i < 0 ||
                    (size_t)iv->as.i >= slot->as.arr.n ||
                    !(slot->k == CV_ARRAY || slot->k == CV_SLICE ||
                      slot->k == CV_TUPLE || slot->k == CV_BYTES))
                    goto assign_fail;
                k = iv->as.i;
                if (p == 1) {
                    if (slot->k == CV_BYTES) {
                        if (!rhs || rhs->k != CV_INT)
                            goto assign_fail;
                        ((char *)slot->as.s.p)[k] = (char)rhs->as.i;
                    } else {
                        ((CtVal *)slot->as.arr.v)[k] = *rhs;
                    }
                } else {
                    if (slot->k == CV_BYTES)
                        goto assign_fail;
                    slot = (CtVal *)&slot->as.arr.v[k];
                }
            } else if (pe->kind == HX_MEMBER) {
                uint32_t fidx = 0;
                bool member_ok = false;

                if (slot->k == CV_TUPLE && !pe->name) {
                    fidx = pe->op;
                    member_ok = fidx < slot->as.arr.n;
                } else if (slot->k == CV_STRUCT && pe->name) {
                    const HirDef *sd = slot->as.agg.def;

                    if (sd)
                        for (uint32_t fi = 0; fi < sd->as.agg.fields.n; fi++)
                            if (sd->as.agg.fields.v[fi]->name == pe->name) {
                                fidx = fi;
                                member_ok = fi < slot->as.agg.n;
                                break;
                            }
                }
                if (!member_ok)
                    goto assign_fail;
                if (p == 1)
                    ((CtVal *)slot->as.agg.v)[fidx] = *rhs;
                else
                    slot = (CtVal *)&slot->as.agg.v[fidx];
            } else {
                goto assign_fail;   /* a slice place is not assignable */
            }
        }
        if (npath == 0 && st->op == AS_SET)
            copy = (rhs && rhs->k == CV_TOKBUF) ? ctv_copy(cx, rhs) : (CtVal *)rhs;
        cx->binds[slotidx].val = copy;
        return 0;
    assign_fail:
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

        /* A range iterable is the range node itself (HIR HX_OTHER/NK_RANGE),
         * with its bounds as operands: read them there (range_loop). */
        if (st->e && st->e->kind == HX_OTHER && st->e->other == NK_RANGE)
            return range_loop(cx, st, mark);
        if (ct_eval_expr_ct(cx, st->e, &iter)) {
            ct_bind_release(cx, mark);
            return 1;
        }
        /* Arrays, slices and tuples all carry their elements in .as.arr;
         * the old test accepted only CV_ARRAY, so a `[]token` from
         * meta.children() (a CV_SLICE) matched nothing and the loop ran
         * zero iterations in silence (ISS-661) while `cs.len`/`cs[i]`
         * worked.  Accept every sequence kind the interpreter produces,
         * and say so when the iterable is none of them. */
        if (iter && (iter->k == CV_ARRAY || iter->k == CV_SLICE ||
                     iter->k == CV_TUPLE)) {
            uint32_t slot = cx->nbinds;

            for (size_t i = 0; i < iter->as.arr.n; i++) {
                /* Every iteration costs fuel: the elements were evaluated once,
                 * but walking them is work the budget must see, or a long loop
                 * over a large array is free and cannot be stopped. */
                if (ct_step(cx, st->pos)) {
                    ct_bind_release(cx, mark);
                    return 1;
                }
                bind_for_var(cx, st, slot, &iter->as.arr.v[i]);
                (void)ct_eval_block_ct(cx, st->then);
                if (cx->broke) { cx->broke = false; break; }
                if (cx->continued) cx->continued = false;
                if (cx->returned) { ct_bind_release(cx, mark); return 0; }
            }
        } else if (iter) {
            sema_diag(cx->sema, SEV_ERROR, 601, st->pos, 0,
                      "a for loop needs an array, slice or tuple in compile-time code");
            cx->trapping = true;
            ct_bind_release(cx, mark);
            return 1;
        }
        ct_bind_release(cx, mark);
        return 0;
    }
    case HS_MATCH: {
        /* A statement match is its HX_MATCH expression with the value
         * discarded (hir_build_stmt builds exactly that in st->e); the
         * interpreter's HX_MATCH case does the arm selection, so a
         * `match` in compile-time code is no longer E601 (ISS-661). */
        return st->e ? ct_eval_expr_ct(cx, st->e, &v) : 0;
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
                  "a compile-time 'when' inside a comptime fn needs the expansion pass");
        cx->trapping = true;
        return 1;
    default:
        sema_diag(cx->sema, SEV_ERROR, 601, st->pos, 0,
                  "statement kind %u is not supported in compile-time code yet", st->kind);
        cx->trapping = true;
        return 1;
    }
}
