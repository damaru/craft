#include "ssa_mut.h"

#include <stdlib.h>
#include <string.h>

bool fn_has_mut_params(const CFn *fn) {
    uint32_t i;

    if (!fn || !fn->pmode)
        return false;
    for (i = 0; i < fn->np; i++)
        if (fn->pmode[i] == PM_MUT)
            return true;
    return false;
}

typedef struct SsaEnv {
    VarId *vars;
    CId *vals;
    uint32_t n;
    uint32_t cap;
} SsaEnv;

static void ssa_set(SsaEnv *e, VarId v, CId val) {
    uint32_t i;

    for (i = 0; i < e->n; i++) {
        if (e->vars[i] == v) {
            e->vals[i] = val;
            return;
        }
    }
    if (e->n == e->cap) {
        size_t ncap = base_cap_grow(e->cap, e->n + 1, sizeof *e->vars, "ssa env");
        e->vars = (VarId *)base_realloc_n(e->vars, ncap, sizeof *e->vars, "ssa env");
        e->vals = (CId *)base_realloc_n(e->vals, ncap, sizeof *e->vals, "ssa env");
        e->cap = (uint32_t)ncap;
    }
    e->vars[e->n] = v;
    e->vals[e->n] = val;
    e->n++;
}

static CId ssa_get(const SsaEnv *e, VarId v) {
    uint32_t i;

    for (i = 0; i < e->n; i++)
        if (e->vars[i] == v)
            return e->vals[i];
    return 0;
}

static CId ssa_apply_env(Core *c, CId expr, const SsaEnv *e) {
    uint32_t i;
    CId cur = expr;

    for (i = 0; i < e->n; i++)
        cur = core_subst(c, cur, e->vars[i], e->vals[i]);
    return cur;
}

static CId build_ret_tuple(Core *c, CId ret_val, const CFn *fn, const SsaEnv *e, Pos at) {
    uint32_t nmut = 0, i, idx = 0;
    CId stack_k[16];
    CId *kids;
    CId res;

    for (i = 0; i < fn->np; i++)
        if (fn->pmode && fn->pmode[i] == PM_MUT)
            nmut++;
    kids = (1 + nmut > 16) ? (CId *)xmalloc((1 + nmut) * sizeof *kids) : stack_k;
    kids[idx++] = ret_val ? ret_val : core_mk(c, CK_TUPLE, core_ty_prim(c, CTY_UNIT), OP_NONE, 0, 0, NULL, 0, at);
    for (i = 0; i < fn->np; i++) {
        if (fn->pmode && fn->pmode[i] == PM_MUT) {
            CId v = ssa_get(e, fn->params[i]);
            kids[idx++] = v ? v : core_mk(c, CK_VAR, fn->ptys[i], OP_NONE, fn->params[i],
                                          fn->pnames ? fn->pnames[i] : 0, NULL, 0, at);
        }
    }
    res = core_mk(c, CK_TUPLE, 0, OP_NONE, 0, 0, kids, idx, at);
    if (kids != stack_k) free(kids);
    return res;
}

static CId ssa_lower_stmt(Core *c, const CFn *fn, CId s, SsaEnv *e, bool *returned) {
    const CNode *nd = core_get(c, s);
    uint32_t i;

    if (!nd)
        return 0;
    switch (nd->k) {
    case CK_ASSIGN: {
        const CNode *lhs = nd->n > 0 ? core_get(c, nd->kid[0]) : NULL;
        CId rhs = nd->n > 1 ? ssa_apply_env(c, nd->kid[1], e) : 0;
        if (lhs && lhs->k == CK_VAR)
            ssa_set(e, (VarId)lhs->lit, rhs);
        return 0;
    }
    case CK_VARDECL: {
        CId init = (nd->n && nd->kid[0]) ? ssa_apply_env(c, nd->kid[0], e) : 0;
        if (init)
            ssa_set(e, (VarId)nd->lit, init);
        return 0;
    }
    case CK_RETURN: {
        CId rv = (nd->n && nd->kid[0]) ? ssa_apply_env(c, nd->kid[0], e) : 0;
        CId tup = build_ret_tuple(c, rv, fn, e, nd->at);
        *returned = true;
        return core_mk(c, CK_RETURN, 0, OP_NONE, 0, 0, &tup, 1, nd->at);
    }
    case CK_BLOCK: {
        for (i = 0; i < nd->n; i++) {
            CId r = ssa_lower_stmt(c, fn, nd->kid[i], e, returned);
            if (*returned)
                return r;
        }
        return 0;
    }
    case CK_IF: {
        CId cond = nd->n > 0 ? ssa_apply_env(c, nd->kid[0], e) : 0;
        SsaEnv e_then = { NULL, NULL, 0, 0 }, e_else = { NULL, NULL, 0, 0 };
        bool r_then = false, r_else = false;
        CId t_res, f_res;
        for (i = 0; i < e->n; i++) {
            ssa_set(&e_then, e->vars[i], e->vals[i]);
            ssa_set(&e_else, e->vars[i], e->vals[i]);
        }
        t_res = nd->n > 1 ? ssa_lower_stmt(c, fn, nd->kid[1], &e_then, &r_then) : 0;
        f_res = nd->n > 2 ? ssa_lower_stmt(c, fn, nd->kid[2], &e_else, &r_else) : 0;
        if (!r_then) {
            CId tup = build_ret_tuple(c, 0, fn, &e_then, nd->at);
            t_res = core_mk(c, CK_RETURN, 0, OP_NONE, 0, 0, &tup, 1, nd->at);
        }
        if (!r_else) {
            CId tup = build_ret_tuple(c, 0, fn, &e_else, nd->at);
            f_res = core_mk(c, CK_RETURN, 0, OP_NONE, 0, 0, &tup, 1, nd->at);
        }
        free(e_then.vars); free(e_then.vals);
        free(e_else.vars); free(e_else.vals);
        *returned = true;
        {
            CId ik[3] = { cond, t_res, f_res };
            return core_mk(c, CK_IF, 0, OP_NONE, 0, 0, ik, 3, nd->at);
        }
    }
    default:
        return 0;
    }
}

CFn *ssa_lower_mut_fn(ProofCx *pcx, const CFn *fn) {
    Core *c = pcx->core;
    CFn *out;
    SsaEnv env = { NULL, NULL, 0, 0 };
    uint32_t i, nmut = 0, idx = 0;
    CId *rt_kids;
    bool returned = false;
    CId body;

    if (!pcx || !fn)
        return NULL;
    if (!fn_has_mut_params(fn))
        return (CFn *)fn;

    out = (CFn *)arena_alloc(pcx->ar, sizeof *out);
    *out = *fn;
    out->pmode = (uint8_t *)arena_alloc(pcx->ar, fn->np * sizeof(uint8_t));
    for (i = 0; i < fn->np; i++) {
        out->pmode[i] = PM_VALUE;
        if (fn->pmode[i] == PM_MUT) {
            nmut++;
            ssa_set(&env, fn->params[i],
                    core_mk(c, CK_VAR, fn->ptys[i], OP_NONE, fn->params[i],
                            fn->pnames ? fn->pnames[i] : 0, NULL, 0, (Pos){ 0, 0 }));
        }
    }

    rt_kids = (CId *)xmalloc((1 + nmut) * sizeof *rt_kids);
    rt_kids[idx++] = fn->ret;
    for (i = 0; i < fn->np; i++)
        if (fn->pmode[i] == PM_MUT)
            rt_kids[idx++] = fn->ptys[i];
    out->ret = core_ty_tuple(c, rt_kids, idx);
    free(rt_kids);

    body = ssa_lower_stmt(c, fn, fn->body, &env, &returned);
    if (!returned) {
        CId tup = build_ret_tuple(c, 0, fn, &env, (Pos){ 0, 0 });
        body = core_mk(c, CK_RETURN, 0, OP_NONE, 0, 0, &tup, 1, (Pos){ 0, 0 });
    }
    out->body = body;
    free(env.vars);
    free(env.vals);
    return out;
}
