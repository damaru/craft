#include "conc.h"

#include <stdio.h>
#include <string.h>

#include "codes.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "strbuf.h"
#include "syntax/ast.h"

typedef struct ConcScopeFrame {
    const HirDef *fn_owner;
    const Region *reg;
    uint32_t scope_id;
    bool has_result_start;
    const Type *err_ty;
    Pos first_start_pos;
} ConcScopeFrame;

#define CONC_MAX_SCOPE_DEPTH 64
static ConcScopeFrame g_scope_stk[CONC_MAX_SCOPE_DEPTH];
static uint32_t g_scope_depth = 0;
static uint32_t g_next_scope_id = 1;

static const HirDef *find_prelude_type(Tc *tc, const char *name) {
    uint32_t i, j;
    Sym s;

    if (!tc || !tc->sema || !tc->names)
        return NULL;
    s = intern(tc->names, name, strlen(name));
    for (i = 0; i < tc->sema->nunits; i++) {
        const HirUnit *u = tc->sema->units[i];
        if (!u || !u->provided)
            continue;
        for (j = 0; j < u->items.n; j++) {
            const HirDef *d = u->items.v[j];
            if (d && d->name == s && (d->kind == DK_STRUCT || d->kind == DK_ENUM))
                return d;
        }
    }
    return NULL;
}

static bool is_result_type(Tc *tc, const Type *t, const Type **out_ok, const Type **out_err) {
    const Type *p = ty_prune(t);

    if (!p || p->kind != TY_ADT || !tc->wk || !tc->wk->result)
        return false;
    if (p->decl != tc->wk->result || p->n < 2)
        return false;
    if (out_ok)  *out_ok  = p->kids[0];
    if (out_err) *out_err = p->kids[1];
    return true;
}

static const Type *check_conc_scope(Tc *tc, HirExpr *e, const Expect *ex) {
    ConcScope *cs;
    const Type *body_ty;
    const Type *res_ty;
    uint32_t sid;
    char rbuf[32];
    const Region *sreg;
    ConcScopeFrame *fr;

    (void)ex;
    if (e->kind != HK_CONC_SCOPE) {
        cs = (ConcScope *)arena_alloc(tc->sema->arena, sizeof *cs);
        memset(cs, 0, sizeof *cs);
        cs->timeout = e->a;
        cs->body = e->block;
        e->ext = cs;
        e->kind = HK_CONC_SCOPE;
    } else {
        cs = (ConcScope *)e->ext;
    }

    if (cs->timeout) {
        Expect u64_ex = { ty_prim(tc->tctx, P_U64), CX_VALUE };
        const Type *tt = check_expr(tc, cs->timeout, &u64_ex);
        if (tt && tt->kind != TY_ERR)
            (void)tc_coerce(tc, cs->timeout, ty_prim(tc->tctx, P_U64));
    }

    sid = g_next_scope_id++;
    cs->scope_id = sid;
    snprintf(rbuf, sizeof rbuf, "'scope_%u", sid);
    sreg = region_named(tc->tctx, intern(tc->names, rbuf, strlen(rbuf)), sid);

    if (g_scope_depth >= CONC_MAX_SCOPE_DEPTH)
        return tc_err(tc, e->pos, E_399, "maximum concurrency scope nesting exceeded");

    fr = &g_scope_stk[g_scope_depth++];
    memset(fr, 0, sizeof *fr);
    fr->fn_owner = tc->fn;
    fr->reg = sreg;
    fr->scope_id = sid;

    body_ty = cs->body ? check_block(tc, cs->body, NULL) : ty_prim(tc->tctx, P_VOID);
    cs->body_ty = body_ty;
    cs->has_result_start = fr->has_result_start;
    cs->err_ty = fr->err_ty;
    g_scope_depth--;

    if (cs->has_result_start && tc->wk && tc->wk->result) {
        const Type *args[2];
        args[0] = body_ty ? body_ty : ty_prim(tc->tctx, P_VOID);
        args[1] = cs->err_ty ? cs->err_ty : ty_err(tc->tctx);
        res_ty = ty_adt(tc->tctx, tc->wk->result, args, 2, NULL, 0, NULL, 0);
    } else {
        res_ty = body_ty ? body_ty : ty_prim(tc->tctx, P_VOID);
    }
    e->ty = res_ty;
    return res_ty;
}

static const Type *check_conc_task(Tc *tc, HirExpr *e, const Expect *ex) {
    ConcTask *ct;
    ConcScopeFrame *fr = NULL;
    const Type *op_ty;
    const Type *task_ty;
    const HirDef *task_decl;

    (void)ex;
    if (e->kind != HK_CONC_TASK) {
        ct = (ConcTask *)arena_alloc(tc->sema->arena, sizeof *ct);
        memset(ct, 0, sizeof *ct);
        ct->is_spawn = (e->other == (uint32_t)NK_SPAWN);
        ct->operand = e->a;
        e->ext = ct;
        e->kind = HK_CONC_TASK;
    } else {
        ct = (ConcTask *)e->ext;
    }

    if (g_scope_depth > 0 && g_scope_stk[g_scope_depth - 1].fn_owner == tc->fn)
        fr = &g_scope_stk[g_scope_depth - 1];

    if (!fr) {
        e->ty = tc_err(tc, e->pos, E_399, "`%s` is only allowed inside a `scope` block",
                       ct->is_spawn ? "spawn" : "start");
        return e->ty;
    }

    op_ty = ct->operand ? check_expr(tc, ct->operand, NULL) : ty_prim(tc->tctx, P_VOID);
    ct->ret_ty = op_ty;
    ct->scope_id = fr->scope_id;

    /* For `start` (not `spawn`), Result-typed children contribute their error
     * type to the enclosing scope's Result(V, E); mismatch is E317. */
    if (!ct->is_spawn && op_ty && op_ty->kind != TY_ERR) {
        const Type *ok_t = NULL, *err_t = NULL;
        if (is_result_type(tc, op_ty, &ok_t, &err_t)) {
            if (!fr->has_result_start) {
                fr->has_result_start = true;
                fr->err_ty = err_t;
                fr->first_start_pos = e->pos;
            } else if (fr->err_ty && ty_prune(fr->err_ty) != ty_prune(err_t)) {
                char b1[64], b2[64];
                ty_str_buf(tc->tctx, fr->err_ty, b1, sizeof b1);
                ty_str_buf(tc->tctx, err_t, b2, sizeof b2);
                (void)tc_err(tc, e->pos, E_317,
                             "`start` children in the same `scope` have incompatible error types `%s` and `%s`",
                             b1, b2);
            }
        }
    }

    task_decl = find_prelude_type(tc, "Task");
    if (task_decl) {
        const Type *rarg = op_ty ? op_ty : ty_prim(tc->tctx, P_VOID);
        task_ty = ty_adt(tc->tctx, task_decl, &rarg, 1, &fr->reg, 1, NULL, 0);
    } else {
        task_ty = op_ty ? op_ty : ty_prim(tc->tctx, P_VOID);
    }
    ct->task_ty = task_ty;
    e->ty = task_ty;
    return task_ty;
}

static const Type *check_conc_select(Tc *tc, HirExpr *e, const Expect *ex) {
    ConcSelect *cs;
    uint32_t i;
    uint32_t n_timeout = 0, n_cancelled = 0, n_default = 0;
    const Type *arm_ty = NULL;
    bool any_err = false;

    if (e->kind != HK_CONC_SELECT) {
        cs = (ConcSelect *)arena_alloc(tc->sema->arena, sizeof *cs);
        memset(cs, 0, sizeof *cs);
        cs->narms = e->narms;
        if (e->narms > 0) {
            cs->arms = (ConcSelectArm *)arena_alloc(tc->sema->arena, e->narms * sizeof *cs->arms);
            for (i = 0; i < e->narms; i++) {
                const Node *an = (e->ast && i < e->ast->list.n) ? e->ast->list.v[i] : NULL;
                cs->arms[i].op_kind = an ? an->aux : 0;
                cs->arms[i].pat = e->arms[i].pat;
                cs->arms[i].op = e->arms[i].guard;
                cs->arms[i].body = e->arms[i].body;
                cs->arms[i].scope = e->arms[i].scope;
                cs->arms[i].pos = e->arms[i].pos;
            }
        }
        e->ext = cs;
        e->kind = HK_CONC_SELECT;
    } else {
        cs = (ConcSelect *)e->ext;
    }

    for (i = 0; i < cs->narms; i++) {
        ConcSelectArm *arm = &cs->arms[i];
        switch ((SelectOp)arm->op_kind) {
        case SEL_TIMEOUT:
            n_timeout++;
            if (n_timeout > 1) {
                (void)tc_err(tc, arm->pos, E_316, "duplicate `timeout` arm in `select`");
                any_err = true;
            }
            if (arm->op) {
                Expect u64_ex = { ty_prim(tc->tctx, P_U64), CX_VALUE };
                const Type *tt = check_expr(tc, arm->op, &u64_ex);
                if (tt && tt->kind != TY_ERR)
                    (void)tc_coerce(tc, arm->op, ty_prim(tc->tctx, P_U64));
            }
            break;
        case SEL_CANCELLED:
            n_cancelled++;
            if (n_cancelled > 1) {
                (void)tc_err(tc, arm->pos, E_316, "duplicate `cancelled` arm in `select`");
                any_err = true;
            }
            break;
        case SEL_DEFAULT:
            n_default++;
            if (n_default > 1) {
                (void)tc_err(tc, arm->pos, E_316, "duplicate `default` arm in `select`");
                any_err = true;
            }
            break;
        case SEL_OP:
        case SEL_RECV:
            if (arm->op)
                (void)check_expr(tc, arm->op, NULL);
            break;
        default:
            (void)tc_err(tc, arm->pos, E_316, "unsupported arm operation in `select`");
            any_err = true;
            break;
        }

        if (arm->body) {
            const Type *bt = check_expr(tc, arm->body, ex);
            if (!arm_ty)
                arm_ty = bt;
            else if (bt && bt->kind != TY_ERR && arm_ty->kind != TY_ERR &&
                     ty_prune(arm_ty) != ty_prune(bt)) {
                arm_ty = ty_prim(tc->tctx, P_VOID);
            }
        }
    }

    if (n_default == 0 && n_cancelled == 0) {
        (void)tc_err(tc, e->pos, E_316, "`select` requires a `cancelled` or `default` arm");
        any_err = true;
    }

    e->ty = any_err ? ty_err(tc->tctx) : (arm_ty ? arm_ty : ty_prim(tc->tctx, P_VOID));
    return e->ty;
}

static const Type *check_conc_barrier(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    e->ty = ty_prim(tc->tctx, P_VOID);
    return e->ty;
}

static void dump_conc_ext(struct Sb *out_p, const HirExpr *e) {
    Sb *out = (Sb *)out_p;
    if (!out || !e)
        return;
    switch (e->kind) {
    case HK_CONC_SCOPE:   sb_puts(out, "conc.scope");   break;
    case HK_CONC_TASK:    sb_puts(out, "conc.task");    break;
    case HK_CONC_SELECT:  sb_puts(out, "conc.select");  break;
    case HK_CONC_BARRIER: sb_puts(out, "conc.barrier"); break;
    default:              sb_puts(out, "conc.ext");     break;
    }
}

void conc_register_types(void) {
    tc_register_other((uint32_t)NK_SCOPE,  check_conc_scope);
    tc_register_other((uint32_t)NK_START,  check_conc_task);
    tc_register_other((uint32_t)NK_SPAWN,  check_conc_task);
    tc_register_other((uint32_t)NK_SELECT, check_conc_select);

    tc_register_ext(HK_CONC_SCOPE,   check_conc_scope);
    tc_register_ext(HK_CONC_TASK,    check_conc_task);
    tc_register_ext(HK_CONC_SELECT,  check_conc_select);
    tc_register_ext(HK_CONC_BARRIER, check_conc_barrier);

    hir_dump_register_ext(HK_CONC_SCOPE,   dump_conc_ext);
    hir_dump_register_ext(HK_CONC_TASK,    dump_conc_ext);
    hir_dump_register_ext(HK_CONC_SELECT,  dump_conc_ext);
    hir_dump_register_ext(HK_CONC_BARRIER, dump_conc_ext);
}
