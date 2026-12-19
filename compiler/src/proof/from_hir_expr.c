#include "from_hir.h"

#include <stdlib.h>
#include <string.h>

#include "codes.h"
#include "syntax/ast.h"

void tr_env_init(TrEnv *env, Sym cur_fn) {
    memset(env, 0, sizeof *env);
    env->cur_fn = cur_fn;
}

void tr_env_free(TrEnv *env) {
    if (!env)
        return;
    free(env->v);
    env->v = NULL;
    env->n = env->cap = 0;
}

void tr_env_push(TrEnv *env, const HirDef *def, Sym name, VarId vid, CId ty) {
    if (env->n == env->cap) {
        size_t ncap = base_cap_grow(env->cap, env->n + 1, sizeof *env->v, "tr_env");
        env->v = (TrBinding *)base_realloc_n(env->v, ncap, sizeof *env->v, "tr_env");
        env->cap = (uint32_t)ncap;
    }
    env->v[env->n].def = def;
    env->v[env->n].name = name;
    env->v[env->n].vid = vid;
    env->v[env->n].ty = ty;
    env->n++;
}

const TrBinding *tr_env_find_def(const TrEnv *env, const HirDef *def) {
    uint32_t i;

    if (!env || !def)
        return NULL;
    for (i = env->n; i > 0; i--) {
        if (env->v[i - 1].def == def)
            return &env->v[i - 1];
    }
    return NULL;
}

const TrBinding *tr_env_find_name(const TrEnv *env, Sym name) {
    uint32_t i;

    if (!env || !name)
        return NULL;
    for (i = env->n; i > 0; i--) {
        if (env->v[i - 1].name == name)
            return &env->v[i - 1];
    }
    return NULL;
}

static COp map_binop(uint32_t op) {
    switch ((BinOp)op) {
    case BIN_ADD:    return OP_ADD;
    case BIN_SUB:    return OP_SUB;
    case BIN_MUL:    return OP_MUL;
    case BIN_DIV:    return OP_DIV;
    case BIN_REM:    return OP_REM;
    case BIN_SHL:    return OP_SHL;
    case BIN_SHR:    return OP_SHR;
    case BIN_BITAND: return OP_BAND;
    case BIN_BITXOR: return OP_BXOR;
    case BIN_BITOR:  return OP_BOR;
    case BIN_LT:     return OP_LT;
    case BIN_LE:     return OP_LE;
    case BIN_GT:     return OP_GT;
    case BIN_GE:     return OP_GE;
    case BIN_EQ:     return OP_EQ;
    case BIN_NE:     return OP_NE;
    case BIN_LAND:   return OP_LAND;
    case BIN_LOR:    return OP_LOR;
    default:         return OP_NONE;
    }
}

static COp map_unop(uint32_t op) {
    switch ((UnOp)op) {
    case UN_NEG:    return OP_NEG;
    case UN_NOT:    return OP_NOT;
    case UN_BITNOT: return OP_BNOT;
    default:        return OP_NONE;
    }
}

CId tr_expr(ProofCx *pcx, const HirExpr *e, FromMode m, TrEnv *env) {
    Core *c = pcx->core;
    Sym owner = env ? env->cur_fn : 0;
    CId ety;
    uint32_t i;

    if (!e)
        return 0;
    if (!policy_check_expr(pcx, e, m, owner))
        return 0;
    ety = e->ty ? tr_type(pcx, e->ty, m, owner, e->pos) : 0;

    switch ((HirExprKind)e->kind) {
    case HX_INT:
        return core_mk(c, CK_LIT_INT, ety ? ety : core_ty_int(c, 32, true),
                       OP_NONE, e->lit.u.i.mag, 0, NULL, 0, e->pos);

    case HX_BOOL:
        return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL),
                       OP_NONE, e->lit.u.b ? 1 : 0, 0, NULL, 0, e->pos);

    case HX_CHAR:
        return core_mk(c, CK_LIT_CHAR, core_ty_prim(c, CTY_CHAR),
                       OP_NONE, e->lit.u.ch, 0, NULL, 0, e->pos);

    case HX_STR:
        return core_mk_str(c, e->lit.u.s.p, e->lit.u.s.n, e->pos);

    case HX_LOCAL: {
        const TrBinding *b = tr_env_find_def(env, e->def);
        if (!b && e->name)
            b = tr_env_find_name(env, e->name);
        if (b)
            return core_mk(c, CK_VAR, ety ? ety : b->ty, OP_NONE, b->vid, b->name, NULL, 0, e->pos);
        return core_mk(c, CK_VAR, ety, OP_NONE, 0, e->def ? e->def->name : e->name, NULL, 0, e->pos);
    }

    case HX_DEF:
    case HX_QUAL:
        if (e->def && e->def->kind == DK_VARIANT) {
            uint64_t disc = e->def->as.variant.has_disc
                          ? e->def->as.variant.disc
                          : (uint64_t)e->def->as.variant.tag;
            return core_mk(c, CK_VARIANT, ety, OP_NONE, disc, e->def->name, NULL, 0, e->pos);
        }
        return core_mk(c, CK_VAR, ety, OP_NONE, 0, e->def ? e->def->name : e->name, NULL, 0, e->pos);

    case HX_BORROW:
    case HX_DEREF:
        /* Shared borrows are transparent in Core (rules.md C.3). */
        return tr_expr(pcx, e->a, m, env);

    case HX_UNARY: {
        COp op = map_unop(e->op);
        CId a = tr_expr(pcx, e->a, m, env);
        if (op == OP_NONE)
            return a;
        return core_mk(c, CK_PRIM, ety, op, 0, 0, &a, 1, e->pos);
    }

    case HX_BINARY: {
        COp op = map_binop(e->op);
        CId kids[2];
        kids[0] = tr_expr(pcx, e->a, m, env);
        kids[1] = tr_expr(pcx, e->b, m, env);
        return core_mk(c, CK_PRIM, ety, op, 0, 0, kids, 2, e->pos);
    }

    case HX_CAST: {
        CId a = tr_expr(pcx, e->a, m, env);
        return core_mk(c, CK_CAST, ety, OP_NONE, 0, 0, &a, 1, e->pos);
    }

    case HX_CALL: {
        Sym fn_name = 0;
        const HirDef *cal_def = e->a ? e->a->def : NULL;
        CId *kids = NULL;
        uint32_t nt = e->tyargs.n, na = e->list.n, total = nt + na;
        CId res;
        if (cal_def) {
            fn_name = cal_def->name;
            if (cal_def->kind == DK_FN || cal_def->kind == DK_METHOD || cal_def->kind == DK_FOREIGN_FN)
                (void)policy_check_fn(pcx, cal_def, m, e->pos);
        } else if (e->a && e->a->name) {
            fn_name = e->a->name;
        }
        if (total > 0)
            kids = (CId *)xmalloc(total * sizeof *kids);
        for (i = 0; i < nt; i++) {
            const HirTy *ht = e->tyargs.v[i];
            kids[i] = (ht && ht->ty) ? tr_type(pcx, ht->ty, m, owner, e->pos) : 0;
        }
        for (i = 0; i < na; i++)
            kids[nt + i] = tr_expr(pcx, e->list.v[i], m, env);
        if (cal_def && cal_def->kind == DK_VARIANT) {
            uint64_t disc = cal_def->as.variant.has_disc
                          ? cal_def->as.variant.disc
                          : (uint64_t)cal_def->as.variant.tag;
            res = core_mk(c, CK_VARIANT, ety, OP_NONE, disc, fn_name, kids + nt, na, e->pos);
        } else {
            res = core_mk(c, CK_CALL, ety, OP_NONE, nt, fn_name, kids, total, e->pos);
        }
        free(kids);
        return res;
    }

    case HX_MEMBER: {
        CId base = tr_expr(pcx, e->a, m, env);
        if (e->name && pcx->in) {
            const char *nm = intern_str(pcx->in, e->name, NULL);
            if (nm && strcmp(nm, "len") == 0)
                return core_mk(c, CK_LEN, ety, OP_NONE, 0, e->name, &base, 1, e->pos);
        }
        return core_mk(c, CK_FIELD, ety, OP_NONE, 0, e->name, &base, 1, e->pos);
    }

    case HX_INDEX: {
        CId kids[2];
        kids[0] = tr_expr(pcx, e->a, m, env);
        kids[1] = tr_expr(pcx, e->b, m, env);
        return core_mk(c, CK_INDEX, ety, OP_NONE, 0, 0, kids, 2, e->pos);
    }

    case HX_SLICEOP: {
        CId kids[3];
        kids[0] = tr_expr(pcx, e->a, m, env);
        kids[1] = tr_expr(pcx, e->b, m, env);
        kids[2] = tr_expr(pcx, e->c, m, env);
        return core_mk(c, CK_SLICE_RANGE, ety, OP_NONE, 0, 0, kids, 3, e->pos);
    }

    case HX_TUPLE:
    case HX_ARRAY:
    case HX_STRUCTLIT: {
        CKind ck = e->kind == HX_TUPLE ? CK_TUPLE
                 : e->kind == HX_ARRAY ? CK_ARRAY : CK_STRUCT;
        CId *kids = e->list.n ? (CId *)xmalloc(e->list.n * sizeof *kids) : NULL;
        CId res;
        for (i = 0; i < e->list.n; i++)
            kids[i] = tr_expr(pcx, e->list.v[i], m, env);
        res = core_mk(c, ck, ety, OP_NONE, 0, e->def ? e->def->name : e->name, kids, e->list.n, e->pos);
        free(kids);
        return res;
    }

    case HX_IF: {
        CId kids[3];
        kids[0] = tr_expr(pcx, e->a, m, env);
        kids[1] = tr_expr(pcx, e->b, m, env);
        kids[2] = e->c ? tr_expr(pcx, e->c, m, env) : 0;
        return core_mk(c, CK_IF, ety, OP_NONE, 0, 0, kids, kids[2] ? 3 : 2, e->pos);
    }

    case HX_MATCH: {
        uint32_t nk = 1 + e->narms;
        CId *kids = (CId *)xmalloc(nk * sizeof *kids);
        CId res;
        kids[0] = tr_expr(pcx, e->a, m, env);
        for (i = 0; i < e->narms; i++) {
            uint32_t saved = env ? env->n : 0;
            CId ak[2];
            ak[0] = tr_pat(pcx, e->arms[i].pat, env);
            ak[1] = tr_expr(pcx, e->arms[i].body, m, env);
            if (env)
                env->n = saved;
            kids[1 + i] = core_mk(c, CK_ARM, 0, OP_NONE, 0, 0, ak, 2, e->arms[i].pos);
        }
        res = core_mk(c, CK_MATCH, ety, OP_NONE, 0, 0, kids, nk, e->pos);
        free(kids);
        return res;
    }

    case HX_BLOCK: {
        if (!e->block)
            return 0;
        {
            uint32_t n = e->block->stmts.n + (e->block->tail ? 1u : 0u);
            CId *kids = n ? (CId *)xmalloc(n * sizeof *kids) : NULL;
            CId res;
            for (i = 0; i < e->block->stmts.n; i++)
                kids[i] = tr_stmt(pcx, e->block->stmts.v[i], m, env);
            if (e->block->tail)
                kids[e->block->stmts.n] = tr_expr(pcx, e->block->tail, m, env);
            res = core_mk(c, CK_BLOCK, ety, OP_NONE, 0, 0, kids, n, e->pos);
            free(kids);
            return res;
        }
    }

    case HX_SIZEOF:
    case HX_ALIGNOF: {
        CId tt = (e->tyarg && e->tyarg->ty) ? tr_type(pcx, e->tyarg->ty, m, owner, e->pos) : 0;
        return core_mk(c, e->kind == HX_SIZEOF ? CK_SIZEOF : CK_ALIGNOF,
                       ety, OP_NONE, 0, 0, &tt, 1, e->pos);
    }

    default:
        return 0;
    }
}

CFn *tr_fn(ProofCx *pcx, const HirDef *f, FromMode m) {
    CFn *fn;
    TrEnv env;
    uint32_t i;

    if (!f || (f->kind != DK_FN && f->kind != DK_METHOD))
        return NULL;
    if (!policy_check_fn(pcx, f, m, f->pos))
        return NULL;

    fn = (CFn *)arena_alloc(pcx->ar, sizeof *fn);
    memset(fn, 0, sizeof *fn);
    fn->name = f->name;
    fn->unit = (f->unit && f->unit->mod) ? f->unit->mod->name : 0;
    fn->diverges = (f->flags & DF_DIVERGES) != 0;

    fn->ntp = f->as.fn.gen.params.n;
    if (fn->ntp) {
        fn->tparams = (CId *)arena_alloc(pcx->ar, fn->ntp * sizeof(CId));
        for (i = 0; i < fn->ntp; i++) {
            const HirDef *tp = f->as.fn.gen.params.v[i];
            fn->tparams[i] = core_ty_param(pcx->core, tp ? tp->name : 0, i);
        }
    }

    tr_env_init(&env, f->name);
    fn->np = f->as.fn.params.n;
    if (fn->np) {
        fn->params = (VarId *)arena_alloc(pcx->ar, fn->np * sizeof(VarId));
        fn->pnames = (Sym *)arena_alloc(pcx->ar, fn->np * sizeof(Sym));
        fn->ptys   = (CId *)arena_alloc(pcx->ar, fn->np * sizeof(CId));
        fn->pmode  = (uint8_t *)arena_alloc(pcx->ar, fn->np * sizeof(uint8_t));
        for (i = 0; i < fn->np; i++) {
            const HirDef *p = f->as.fn.params.v[i];
            const Type *pt = p ? p->ty : NULL;
            CParamMode pm = PM_VALUE;
            if (pt && pt->kind == TY_MUT) pm = PM_MUT;
            else if (pt && pt->kind == TY_REF) pm = PM_REF;
            fn->params[i] = proof_cx_fresh_var(pcx);
            fn->pnames[i] = p ? p->name : 0;
            fn->ptys[i]   = pt ? tr_type(pcx, pt, m, f->name, p ? p->pos : f->pos) : core_ty_prim(pcx->core, CTY_UNIT);
            fn->pmode[i]  = (uint8_t)pm;
            tr_env_push(&env, p, fn->pnames[i], fn->params[i], fn->ptys[i]);
        }
    }
    fn->ret = (f->as.fn.ret && f->as.fn.ret->ty)
            ? tr_type(pcx, f->as.fn.ret->ty, m, f->name, f->pos)
            : core_ty_prim(pcx->core, CTY_UNIT);

    if (f->as.fn.body) {
        uint32_t n = f->as.fn.body->stmts.n + (f->as.fn.body->tail ? 1u : 0u);
        CId *kids = n ? (CId *)xmalloc(n * sizeof *kids) : NULL;
        for (i = 0; i < f->as.fn.body->stmts.n; i++)
            kids[i] = tr_stmt(pcx, f->as.fn.body->stmts.v[i], m, &env);
        if (f->as.fn.body->tail)
            kids[f->as.fn.body->stmts.n] = tr_expr(pcx, f->as.fn.body->tail, m, &env);
        fn->body = core_mk(pcx->core, CK_BLOCK, 0, OP_NONE, 0, 0, kids, n, f->as.fn.body->pos);
        free(kids);
    }

    tr_env_free(&env);
    proof_cx_add_fn(pcx, fn);
    return fn;
}
