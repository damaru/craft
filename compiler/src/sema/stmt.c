#include "sema/tc.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"
#include "sema/sema.h"
#include <string.h>

/* ct/interp_expr.c: records a function-local `const`'s initialiser so the
   compile-time evaluator can fold it when a type names the binding, for
   example an array length. Declared here rather than in a header
   because the interpreter owns the registry and no other caller needs it. */
void ct_local_const_register(Sema *s, HirDef *d, const HirExpr *init,
                             const HirTy *ty);

/* blocks, bindings and the statement kinds whose typing needs no
   other construct. Assignment, loops, `if` and local items are registered by
   later tasks in the statement row tables; their rows report E399 until then.
   The defer body is typed at the `defer`, so a `return`, `break` or `continue`
   that leaves it is reported here (E300, decision); `?` is found by a
   small pre-scan because its checker belongs to typeck. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool is_void(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

static bool expect_void(const Expect *ex) {
    return ex && ex->ty && !has_err(ex->ty) && is_void(ex->ty);
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static const Type *result_ty(Tc *tc) {
    if (tc->expect && tc->expect->ty)
        return tc->expect->ty;
    if (tc->fn && tc->fn->ty && tc->fn->ty->kind == TY_FN)
        return tc->fn->ty->elem;
    return NULL;
}


static void scan_expr(Tc *tc, HirExpr *e);
static void scan_block(Tc *tc, HirBlock *b);

static bool diverges(Tc *tc, const HirBlock *b);

/* loop.c's answer for a loop or a label chain around one (§10.3), tri-state:
   1 = no exit edge, 0 = has one, -1 = not a loop. Declared here rather than
   in tc.h to keep this change off the shared header. */
int tc_loop_diverges(const HirStmt *st, const HirDef *label);

/* Divergence of a value expression, used for match arms and for the
   statement forms that carry a block. Only the shapes a body actually
   reaches are recognised; anything else may fall through.

   The call arm is §8.2's "or a diverging call": `trap(msg)`, `unreachable`
   and `longjmp` never return (§13.1, spec/errors.md §5) and neither does a
   function declared `diverges` (§6.3), which is what tc_expr_diverges
   answers. Divergence is NOT inferred from a body that happens to trap
   everywhere: §8.2 keeps such a function an ordinary one with its declared
   result type, and the `diverges` marker is the contract (its body is
   checked by E019). */
static bool expr_diverges(Tc *tc, const HirExpr *e) {
    uint32_t i;

    if (!e)
        return false;
    if (tc_expr_diverges(tc, e))
        return true;
    if (e->kind == HX_BLOCK)
        return diverges(tc, e->block);
    if (e->kind == HX_IF)
        return e->c && expr_diverges(tc, e->b) && expr_diverges(tc, e->c);
    if (e->kind == HX_MATCH) {
        if (!e->arms || e->narms == 0)
            return false;
        for (i = 0; i < e->narms; i++)
            if (!expr_diverges(tc, e->arms[i].body))
                return false;
        return true;
    }
    return false;
}

static bool stmt_diverges(Tc *tc, const HirStmt *st) {
    if (!st)
        return false;
    /* §8.2: "every path ends in `return`, `break`, `continue`, or a diverging
       call". A `break` or `continue` in value position leaves the block
       without falling through its end, so it ends the path like a `return`. */
    if (st->kind == HS_RETURN || st->kind == HS_BREAK ||
        st->kind == HS_CONTINUE)
        return true;
    if (st->kind == HS_ASM)
        return st->asm_s && (st->asm_s->opts & ASM_OPT_NORETURN) != 0;
    /* A statement-position match diverts when every arm does; hir_build_stmt
       keeps the match expression in st->e. */
    if (st->kind == HS_MATCH)
        return expr_diverges(tc, st->e);
    /* A label is a wrapper, not a statement of its own (grammar.md §2.6
       `label_stmt = ident ":" stmt`): `done: return i;` at the end of a
       value-returning body ends every path in `return` just as the bare
       `return i;` does, so §8.2 accepts the block without a tail. Look
       through the label's one-statement block to the statement under it. */
    if (st->kind == HS_LABEL) {
        int d = tc_loop_diverges(st, NULL);   /* the label may wrap a loop */

        return d >= 0 ? d != 0 : diverges(tc, st->then);
    }
    if (st->kind == HS_BLOCK || st->kind == HS_UNSAFE)
        return diverges(tc, st->then);
    /* §10.3: a `while` with the literal condition `true` (or a `for` with no
       condition) and no `break` that targets it has no exit edge, so the
       block's end is unreachable just as for a diverging call. */
    if (st->kind == HS_WHILE || st->kind == HS_FOR)
        return tc_loop_diverges(st, NULL) > 0;
    /* `unsafe {... }` and `{... }` in statement position arrive as an
       expression statement over a block expression, not as HS_UNSAFE or
       HS_BLOCK, so a body ending `unsafe { return e; }` needs the same
       look-through or it gets the false E300 of the label case above. The
       same statement carries a bare `trap("boom");` for the call arm. */
    if (st->kind == HS_EXPR)
        return expr_diverges(tc, st->e);
    /* `if cond {... } else {... }` diverges when both branches do; without an
       else the condition may fall through, so only the then-branch is no
       guarantee of divergence. */
    if (st->kind == HS_IF)
        return st->els && diverges(tc, st->then) && diverges(tc, st->els);
    return false;
}

static bool diverges(Tc *tc, const HirBlock *b) {
    return b && b->stmts.n && stmt_diverges(tc, b->stmts.v[b->stmts.n - 1]);
}

/* ---- jump out of a defer body ---- */

static void scan_stmt(Tc *tc, HirStmt *st) {
    if (!st || st->kind == HS_ITEM || st->kind == HS_DEFER)
        return;
    scan_expr(tc, st->e);
    scan_expr(tc, st->init);
    scan_block(tc, st->then);
    scan_block(tc, st->els);
    if (st->kids)
        for (uint32_t i = 0; i < st->kids->n; i++)
            scan_stmt(tc, st->kids->v[i]);
}

static void scan_block(Tc *tc, HirBlock *b) {
    if (!b)
        return;
    for (uint32_t i = 0; i < b->stmts.n; i++)
        scan_stmt(tc, b->stmts.v[i]);
    scan_expr(tc, b->tail);
}

static void scan_expr(Tc *tc, HirExpr *e) {
    if (!e || e->kind == HX_CLOSURE)
        return;
    if (e->kind == HX_TRY) {
        (void)tc_err(tc, e->pos, E_300, "'?' cannot leave a defer body");
        /* Mark the node: the type pass must not add a second diagnostic for
           the same `?` (it reports the typeck gap only for unmarked nodes). */
        e->ty = ty_err(tc->tctx);
        return;
    }
    scan_expr(tc, e->a);
    scan_expr(tc, e->b);
    scan_expr(tc, e->c);
    for (uint32_t i = 0; i < e->list.n; i++)
        scan_expr(tc, e->list.v[i]);
    scan_block(tc, e->block);
    for (uint32_t i = 0; i < e->narms; i++) {
        scan_expr(tc, e->arms[i].guard);
        scan_expr(tc, e->arms[i].body);
    }
}

/* ---- blocks ---- */

const Type *check_block(Tc *tc, HirBlock *b, const Expect *ex) {
    const Type *t;

    if (!tc)
        return NULL;
    if (!b)
        return void_ty(tc);

    bool tail_if = !expect_void(ex) && !b->tail && b->stmts.n > 0 &&
                   ex && ex->ty && !has_err(ex->ty) && !is_void(ex->ty) &&
                   b->stmts.v[b->stmts.n - 1] &&
                   b->stmts.v[b->stmts.n - 1]->kind == HS_IF &&
                   b->stmts.v[b->stmts.n - 1]->els != NULL &&
                   !diverges(tc, b);
    uint32_t nstmt = tail_if ? b->stmts.n - 1 : b->stmts.n;

    tc_scope_push(tc);
    for (uint32_t i = 0; i < nstmt; i++)
        (void)check_stmt(tc, b->stmts.v[i], NULL);

    if (tail_if) {
        HirStmt *st = b->stmts.v[b->stmts.n - 1];
        HirExpr *ife = hexpr_new(tc->sema, HX_IF, st->pos);
        HirExpr *tb = hexpr_new(tc->sema, HX_BLOCK,
                                st->then ? st->then->pos : st->pos);
        HirExpr *eb = hexpr_new(tc->sema, HX_BLOCK,
                                st->els ? st->els->pos : st->pos);

        tb->block = st->then;
        eb->block = st->els;
        ife->hyg = st->hyg;
        ife->ast = st->ast;
        ife->a = st->e;
        ife->b = tb;
        ife->c = eb;
        b->tail = ife;
        b->stmts.n--;
        t = check_expr(tc, b->tail, ex);
        if (ex && ex->ty && !has_err(ex->ty) && !has_err(t))
            t = tc_coerce(tc, b->tail, ex->ty);
    } else if (expect_void(ex)) {
        if (b->tail)
            (void)check_expr(tc, b->tail, NULL);
        t = void_ty(tc);
    } else if (b->tail) {
        t = check_expr(tc, b->tail, ex);
        if (ex && ex->ty && !has_err(ex->ty) && !has_err(t))
            t = tc_coerce(tc, b->tail, ex->ty);
    } else {
        t = void_ty(tc);
        /* §8.2: a block whose every path ends in `return`, `break`,
           `continue` or a diverging call "may stand in value position without
           a tail; it has no value and is accepted where any type is
           expected". It therefore imposes no constraint on the expectation:
           take the expected type for the block's own node (so a diverging
           function body, branch or arm is not later rejected by a coercion
           against the `void` it would otherwise carry) instead of unifying
           the expectation with `void`. */
        if (diverges(tc, b)) {
            if (ex && ex->ty && !has_err(ex->ty))
                t = ex->ty;
        } else if (ex && ex->ty && !has_err(ex->ty) && !is_void(ex->ty)) {
            const Type *want = ty_prune(ex->ty);

            if (want && want->kind == TY_VAR && tc->infer) {
                (void)tc_unify(tc, want, t,
                               (InferOrigin){ b->pos, "body result" });
            } else {
                char ts[192];

                ty_str_buf(tc->tctx, want, ts, sizeof ts);
                t = tc_err(tc, b->pos, E_300,
                           "block has no tail expression, but '%s' is expected", ts);
            }
        }
    }

    tc_scope_pop(tc);
    return t;
}

/* ---- const / var ---- */

static bool simple_binder(const HirPat *p) {
    return !p || p->kind == HP_BIND || p->kind == HP_WILD;
}

static bool mutable_stmt(const HirStmt *st) {
    return st->ast && st->ast->kind == NK_LET && st->ast->aux == LET_VAR;
}

static void bind_simple(Tc *tc, HirStmt *st, const Type *t) {
    HirPat *p = st->pat;
    HirDef *d;
    bool mut = mutable_stmt(st);

    if (!p || p->kind != HP_BIND || !p->def)
        return;
    d = p->def;
    d->ty = t;
    p->ty = t;   /* the dump and later passes read the pattern's type */
    d->as.local.ty = st->ty;
    if (mut) {
        d->flags |= DF_MUTABLE;
    } else {
        d->flags &= ~(uint32_t)DF_MUTABLE;
        /* A function-local `const` (the only immutable local: `let` is not a
           keyword) is a compile-time name when a type uses it, exactly as an
           item-level const is (§4.3, §6.1). */
        ct_local_const_register(tc->sema, d, st->init, st->ty);
    }
    tc_scope_bind(tc, d);
}

const Type *check_let(Tc *tc, HirStmt *st, const Expect *ex) {
    const Type *t = NULL;
    bool is_ghost;
    bool prev_ghost;

    if (!tc || !st)
        return NULL;
    if (!simple_binder(st->pat))
        return tc_slot(tc, TC_SLOT_LET_PAT)->fn.let_pat(tc, st, ex);

    is_ghost = st->pat && st->pat->def && (st->pat->def->flags & DF_GHOST) != 0;
    prev_ghost = tc->in_ghost;
    if (is_ghost)
        tc->in_ghost = true;

    if (st->ty) {
        size_t before = tc->diags ? diags_count(tc->diags, SEV_ERROR) : 0;
        bool ty_bad;

        t = ty_elab(tc, st->ty, TYOF_LOCAL);
        /* a declared type that just failed -- an array bound whose
           length is not a compile-time constant, say -- can leave `t` holding
           the bound's own type (the local `const N: usize = x as usize;`
           leaves `[N]i32` as `usize`). Typing the initialiser against that
           would add a misleading E300 "array literal cannot initialize type
           'usize'" and a later E505 on the binding's use; the length's E511
           at the culprit already said what is wrong. Error-type the binding
           (the same rule applied to an item const's declared type)
           and check the initialiser against that error type so its own
           sub-expressions are still typed, quietly. */
        ty_bad = tc->diags && diags_count(tc->diags, SEV_ERROR) > before;
        if (ty_bad)
            t = ty_err(tc->tctx);
        if (is_void(t) && !is_ghost)
            t = tc_err(tc, st->pos, E_319,
                       "a binding cannot have type 'void'");
        if (st->init) {
            Expect want;

            want.ty = t;
            want.cx = CX_VALUE;
            /* An error-typed expectation keeps the initialiser's own checks
               quiet (check_array returns on an error type rather than
               reporting E300/E311 against a type the declaration never had). */
            (void)check_expr(tc, st->init, &want);
            if (!has_err(t) && !has_err(st->init->ty))
                (void)tc_coerce(tc, st->init, t);
        } else if (!has_err(t)) {
            (void)tc_require_zeroable(tc, t, st->pos, "a binding without an initializer");
        }
    } else if (st->init) {
        const Type *def = NULL;

        if (tc->dyn && tc->dyn->omitted)
            def = tc->dyn->omitted(tc->dyn->self, tc,
                                   st->pat ? st->pat->def : NULL);
        if (def) {
            Expect want;
            want.ty = def;
            want.cx = CX_VALUE;
            (void)check_expr(tc, st->init, &want);
            if (!has_err(st->init->ty))
                (void)tc_coerce(tc, st->init, def);
            t = def;
        } else {
            t = check_expr(tc, st->init, NULL);
        }
        if (is_void(t) && !is_ghost)
            t = tc_err(tc, st->pos, E_319,
                       "a binding cannot have type 'void'");
    } else {
        t = tc_err(tc, st->pos, E_311,
                   "cannot infer the type of the binding; add a type annotation");
    }

    tc->in_ghost = prev_ghost;
    bind_simple(tc, st, t);
    return void_ty(tc);
}

/* ---- return ---- */

const Type *check_return(Tc *tc, HirStmt *st, const Expect *ex) {
    const Type *want;

    (void)ex;
    if (!tc || !st)
        return NULL;

    if (tc->defer_depth > 0) {
        if (st->e)
            (void)check_expr(tc, st->e, NULL);
        (void)tc_err(tc, st->pos, E_300, "'return' cannot leave a defer body");
        return void_ty(tc);
    }

    want = result_ty(tc);
    if (!want || has_err(want)) {
        if (st->e)
            (void)check_expr(tc, st->e, NULL);
        return void_ty(tc);
    }

    if (is_void(want)) {
        if (st->e) {
            char ts[192];

            (void)check_expr(tc, st->e, NULL);
            if (st->e->kind == HX_TUPLE && st->e->list.n == 0 &&
                st->e->ty && ty_is_prim(ty_prune(st->e->ty), P_VOID)) {
                /* Q205: `return;` returns the empty value. */
                st->e = NULL;
                return void_ty(tc);
            }
            ty_str_buf(tc->tctx, ty_prune(st->e->ty), ts, sizeof ts);
            (void)tc_err(tc, st->pos, E_300,
                         "return with a value of type '%s' in a function returning 'void'",
                         ts);
        }
        return void_ty(tc);
    }

    if (!st->e) {
        char ts[192];

        ty_str_buf(tc->tctx, ty_prune(want), ts, sizeof ts);
        (void)tc_err(tc, st->pos, E_300,
                     "return without a value in a function returning '%s'", ts);
        return void_ty(tc);
    }

    {
        Expect wexp;

        wexp.ty = want;
        wexp.cx = CX_VALUE;
        (void)check_expr(tc, st->e, &wexp);
        /* a diverging call ends a value path (§8.2), so it is legal
           where the result type is expected. tc_coerce recognises it and
           stamps the call with that type without building a coercion node,
           which is the emitter's only record of the value the `return` has to
           supply. Skipping the coercion for a diverging operand left the
           call `void`, so `return trap("x")` emitted `return <void call>;`
           and the C compiler rejected it. */
        if (!has_err(st->e->ty))
            (void)tc_coerce(tc, st->e, want);
    }
    return void_ty(tc);
}

/* ---- defer ---- */

static bool is_result(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_ADT && t->n == 2;
}

const Type *check_defer(Tc *tc, HirStmt *st, const Expect *ex) {
    bool bound;
    uint32_t d0;

    (void)ex;
    if (!tc || !st)
        return NULL;

    bound = st->ast && st->ast->kind == NK_DEFER && st->ast->name != 0;
    if (bound) {
        const Type *res = ty_prune(result_ty(tc));

        if (res && res->kind != TY_ERR &&
            !(is_result(res) && tc->wk && res->decl == tc->wk->result))
            (void)tc_err(tc, st->pos, E_300,
                         "'defer (e)' needs a function that returns Result(T, E)");
    }

    if (st->then) {
        scan_block(tc, st->then);
        d0 = tc->defer_depth;
        tc->defer_depth++;
        (void)check_block(tc, st->then, NULL);
        tc->defer_depth = d0;
    }
    return void_ty(tc);
}
/* Statement-position `if`. `HirStmt` for HS_IF keeps the condition in `e` and
   the branches as blocks, which the HX_IF checker cannot consume, so the
   statement form is typed here: bool condition, both blocks checked, and the
   statement itself yields void. Value-position `if` stays with check_if. */
static const Type *check_if_stmt(Tc *tc, HirStmt *st) {
    if (st->e) {
        const Type *c = ty_prune(check_expr(tc, st->e, NULL));

        if (c && !has_err(c) && !ty_is_prim(c, P_BOOL) &&
            tc->dyn && tc->dyn->truthy) {
            HirExpr *nc = tc->dyn->truthy(tc->dyn->self, tc, st->e);

            if (nc) {
                st->e = nc;
                c = ty_prune(nc->ty);
            }
        }
        if (c && !has_err(c) && !ty_is_prim(c, P_BOOL))
            /* Positioned on the condition, which has already returned from
               check_expr and so carries its own expansion stamp. */
            (void)tc_err_child(tc, st->e->hyg, st->e->pos, E_300,
                               "if condition must be bool");
    }
    if (st->then)
        (void)check_block(tc, st->then, NULL);
    if (st->els)
        (void)check_block(tc, st->els, NULL);
    return void_ty(tc);
}

/* ---- dispatch ---- */

static void check_asm_template(Tc *tc, const HirAsm *a) {
    const char *tpl;
    size_t len = 0, i = 0;

    if (!a || !a->has_tpl)
        return;
    tpl = a->tpl ? intern_str(tc->sema->in, a->tpl, &len) : "";
    while (i < len) {
        if (tpl[i] == '{') {
            if (i + 1 < len && tpl[i + 1] == '{') {
                i += 2;
                continue;
            }
            size_t j = i + 1;
            uint32_t idx = 0;
            bool any = false;

            while (j < len && tpl[j] >= '0' && tpl[j] <= '9') {
                any = true;
                if (idx < 100000u)
                    idx = idx * 10u + (uint32_t)(tpl[j] - '0');
                j++;
            }
            if (!any || j >= len || tpl[j] != '}') {
                (void)tc_err(tc, a->tpl_pos, E_300,
                             "invalid placeholder in asm template (use '{0}', '{{', or '}}')");
                return;
            }
            if (idx >= a->nops) {
                (void)tc_err(tc, a->tpl_pos, E_300,
                             "asm template placeholder '{%u}' out of range (have %u operand%s)",
                             idx, a->nops, a->nops == 1 ? "" : "s");
            }
            i = j + 1;
        } else if (tpl[i] == '}') {
            if (i + 1 < len && tpl[i + 1] == '}') {
                i += 2;
                continue;
            }
            (void)tc_err(tc, a->tpl_pos, E_300,
                         "unmatched '}' in asm template (escape as '}}')");
            return;
        } else {
            i++;
        }
    }
}

static bool asm_expr_is_place(const HirExpr *e) {
    if (!e)
        return false;
    return e->kind == HX_LOCAL || e->kind == HX_DEF || e->kind == HX_QUAL ||
           e->kind == HX_MEMBER || e->kind == HX_INDEX || e->kind == HX_UNARY;
}

static const Type *check_asm_stmt(Tc *tc, HirStmt *st) {
    const HirAsm *a = st ? st->asm_s : NULL;

    if (!tc->in_unsafe)
        (void)tc_err(tc, st->pos, E_400, "inline assembly requires `unsafe`");
    if (!a)
        return void_ty(tc);
    check_asm_template(tc, a);
    for (uint32_t i = 0; i < a->nops; i++) {
        const HirAsmOp *op = &a->ops[i];
        Expect sub;

        if (op->kind != HASM_CONST) {
            const char *rn = op->reg ? intern_str(tc->sema->in, op->reg, NULL) : "";

            if (op->is_phys) {
                if (!rn[0])
                    (void)tc_err(tc, op->pos, E_300, "empty physical register name in asm");
            } else if (strcmp(rn, "reg") != 0 && strcmp(rn, "freg") != 0 &&
                       strcmp(rn, "vreg") != 0) {
                (void)tc_err(tc, op->pos, E_300,
                             "unknown asm register class '%s' (expected 'reg', 'freg', or 'vreg')",
                             rn);
            }
        }
        if (!op->expr)
            continue;
        sub.ty = NULL;
        if (op->kind == HASM_OUT || op->kind == HASM_INOUT || op->kind == HASM_LATEOUT) {
            sub.cx = CX_EXCL;
            (void)check_expr(tc, op->expr, &sub);
            if (!asm_expr_is_place(op->expr)) {
                (void)tc_err(tc, op->expr->pos, E_300,
                             "asm output operand must be a mutable place");
            } else if (op->expr->kind == HX_LOCAL && op->expr->def &&
                       !(op->expr->def->flags & DF_MUTABLE)) {
                (void)tc_err(tc, op->expr->pos, E_003,
                             "cannot write to immutable binding in asm output");
            }
        } else {
            sub.cx = CX_VALUE;
            (void)check_expr(tc, op->expr, &sub);
        }
    }
    return void_ty(tc);
}

const Type *check_stmt(Tc *tc, HirStmt *st, const Expect *ex) {
    if (!tc || !st)
        return NULL;

    switch (st->kind) {
    case HS_ITEM:
        if (st->def) {
            switch (st->def->kind) {
            case DK_STRUCT: (void)tc_item_struct(tc, st->def); break;
            case DK_UNION:  (void)tc_item_union(tc, st->def); break;
            case DK_ENUM:   (void)tc_item_enum(tc, st->def); break;
            case DK_ALIAS:  (void)tc_item_alias(tc, st->def); break;
            case DK_CONST:  (void)tc_item_const(tc, st->def); break;
            case DK_VAR:    (void)tc_item_var(tc, st->def); break;
            default:
                break;
            }
        }
        return void_ty(tc);
    case HS_EXPR:
        if (st->e)
            (void)check_expr(tc, st->e, NULL);
        return void_ty(tc);
    case HS_LET:
        return check_let(tc, st, ex);
    case HS_ASSIGN:
        return check_assign(tc, st, ex);
    case HS_IF:
        return check_if_stmt(tc, st);
    case HS_RETURN:
        return check_return(tc, st, ex);
    case HS_DEFER:
        return check_defer(tc, st, ex);
    case HS_BLOCK:
        (void)check_block(tc, st->then, NULL);
        return void_ty(tc);
    case HS_UNSAFE: {
        bool u0 = tc->in_unsafe;

        tc->in_unsafe = true;
        (void)check_block(tc, st->then, NULL);
        tc->in_unsafe = u0;
        return void_ty(tc);
    }
    case HS_WHILE:
        return check_while(tc, st, ex);
    case HS_FOR:
        return check_for(tc, st, ex);
    case HS_LABEL:
        /* A label names a following statement; the builder keeps it in then.
           Check it in the enclosing scope so `lbl: var x = 1;` stays visible
           to subsequent statements in the same block. */
        if (st->then) {
            for (uint32_t i = 0; i < st->then->stmts.n; i++)
                (void)check_stmt(tc, st->then->stmts.v[i], NULL);
            if (st->then->tail)
                (void)check_expr(tc, st->then->tail, NULL);
        }
        return void_ty(tc);
    case HS_ASM:
        return check_asm_stmt(tc, st);
    case HS_GOTO:
        /* §8.6: `goto` is allowed only inside an `unsafe` block; a `goto`
           outside one is E403 (§12.4). The block and label scope rules,
           goto into the scope of an owner or a `defer`, and the backward and
           forward-jump rules over owners and `defer` (E403) belong to the
           SIR CFG/borrow-checker stage (§10.12); target resolution is there
           too, and a goto itself has no type and transfers no value. */
        if (!tc->in_unsafe)
            (void)tc_err(tc, st->pos, E_403,
                         "`goto` requires `unsafe`");
        return void_ty(tc);
    case HS_BREAK:
    case HS_CONTINUE:
        if (tc->defer_depth > 0) {
            (void)tc_err(tc, st->pos, E_300,
                         "'%s' cannot leave a defer body",
                         st->kind == HS_BREAK ? "break" : "continue");
            return void_ty(tc);
        }
        if (st->kind == HS_BREAK)
            return check_break(tc, st, ex);
        return check_continue(tc, st, ex);
    default:
        return tc_row_stmt(tc, st->kind)->fn.stmt(tc, st, ex);
    }
}
