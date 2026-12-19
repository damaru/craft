#include "from_hir.h"

#include <stdlib.h>
#include <string.h>

#include "codes.h"
#include "syntax/ast.h"

static const char *sym_name_of(const ProofCx *pcx, Sym s) {
    if (!s || !pcx || !pcx->in)
        return "";
    {
        const char *t = intern_str(pcx->in, s, NULL);
        return t ? t : "";
    }
}

static COp map_ast_binop(uint16_t aux) {
    switch ((BinOp)aux) {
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

static CId tr_ast_ty(ProofCx *pcx, const Node *n) {
    Core *c = pcx->core;
    const char *nm;

    if (!n)
        return core_ty_prim(c, CTY_UNIT);
    nm = sym_name_of(pcx, n->name);
    if (strcmp(nm, "bool") == 0)  return core_ty_prim(c, CTY_BOOL);
    if (strcmp(nm, "char") == 0)  return core_ty_prim(c, CTY_CHAR);
    if (strcmp(nm, "void") == 0)  return core_ty_prim(c, CTY_UNIT);
    if (strcmp(nm, "str") == 0)   return core_ty_prim(c, CTY_STR);
    if (strcmp(nm, "i8") == 0)    return core_ty_int(c, 8, true);
    if (strcmp(nm, "i16") == 0)   return core_ty_int(c, 16, true);
    if (strcmp(nm, "i32") == 0)   return core_ty_int(c, 32, true);
    if (strcmp(nm, "i64") == 0)   return core_ty_int(c, 64, true);
    if (strcmp(nm, "u8") == 0)    return core_ty_int(c, 8, false);
    if (strcmp(nm, "u16") == 0)   return core_ty_int(c, 16, false);
    if (strcmp(nm, "u32") == 0)   return core_ty_int(c, 32, false);
    if (strcmp(nm, "u64") == 0)   return core_ty_int(c, 64, false);
    if (strcmp(nm, "isize") == 0) return core_ty_int(c, pcx->tgt.isize_bits, true);
    if (strcmp(nm, "usize") == 0) return core_ty_int(c, pcx->tgt.usize_bits, false);
    return core_ty_struct(c, n->name, NULL, 0);
}

static CId tr_ast_expr(ProofCx *pcx, const Node *n, TrEnv *env) {
    Core *c = pcx->core;
    Pos pos;
    uint32_t i;

    if (!n)
        return 0;
    pos = node_pos(n);

    switch ((NodeKind)n->kind) {
    case NK_INT:
        return core_mk(c, CK_LIT_INT, core_ty_int(c, 32, true), OP_NONE, n->val, 0, NULL, 0, pos);
    case NK_BOOL:
        return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE, n->val ? 1 : 0, 0, NULL, 0, pos);
    case NK_CHAR:
        return core_mk(c, CK_LIT_CHAR, core_ty_prim(c, CTY_CHAR), OP_NONE, n->val, 0, NULL, 0, pos);
    case NK_IDENT: {
        const TrBinding *b = tr_env_find_name(env, n->name);
        if (b)
            return core_mk(c, CK_VAR, b->ty, OP_NONE, b->vid, b->name, NULL, 0, pos);
        return core_mk(c, CK_VAR, 0, OP_NONE, 0, n->name, NULL, 0, pos);
    }
    case NK_UNARY: {
        CId a = tr_ast_expr(pcx, n->a, env);
        COp op = n->aux == UN_NEG ? OP_NEG : n->aux == UN_NOT ? OP_NOT : OP_BNOT;
        if (n->aux == UN_ADDR || n->aux == UN_MUTADDR || n->aux == UN_DEREF)
            return a;
        return core_mk(c, CK_PRIM, a ? core_get(c, a)->ty : 0, op, 0, 0, &a, 1, pos);
    }
    case NK_BINARY: {
        CId kids[2];
        COp op = map_ast_binop(n->aux);
        CId ty;
        kids[0] = tr_ast_expr(pcx, n->a, env);
        kids[1] = tr_ast_expr(pcx, n->b, env);
        ty = (op >= OP_EQ && op <= OP_GE) || op == OP_LAND || op == OP_LOR
           ? core_ty_prim(c, CTY_BOOL)
           : (kids[0] ? core_get(c, kids[0])->ty : core_ty_int(c, 32, true));
        return core_mk(c, CK_PRIM, ty, op, 0, 0, kids, 2, pos);
    }
    case NK_CALL: {
        Sym fn_nm = n->a ? n->a->name : 0;
        CId *kids = n->list.n ? (CId *)xmalloc(n->list.n * sizeof *kids) : NULL;
        CId res;
        for (i = 0; i < n->list.n; i++)
            kids[i] = tr_ast_expr(pcx, n->list.v[i], env);
        res = core_mk(c, CK_CALL, 0, OP_NONE, 0, fn_nm, kids, n->list.n, pos);
        free(kids);
        return res;
    }
    default:
        return 0;
    }
}

/* Elaborate an AST proposition node (eq, holds, ->, forall, exists) into Core. */
CId tr_prop_node(ProofCx *pcx, const Node *n, TrEnv *env) {
    Core *c = pcx->core;
    CId prop_ty = core_ty_prim(c, CTY_PROP);
    Pos pos;

    if (!n)
        return 0;
    pos = node_pos(n);

    if (n->kind == NK_CALL && n->a && n->a->kind == NK_IDENT) {
        const char *nm = sym_name_of(pcx, n->a->name);
        if (strcmp(nm, "eq") == 0 && n->list.n == 3) {
            CId kids[3];
            kids[0] = tr_ast_ty(pcx, n->list.v[0]);
            kids[1] = tr_ast_expr(pcx, n->list.v[1], env);
            kids[2] = tr_ast_expr(pcx, n->list.v[2], env);
            return core_mk(c, CK_EQ, prop_ty, OP_NONE, 0, 0, kids, 3, pos);
        }
        if (strcmp(nm, "holds") == 0 && n->list.n == 1) {
            CId b = tr_ast_expr(pcx, n->list.v[0], env);
            return core_mk(c, CK_HOLDS, prop_ty, OP_NONE, 0, 0, &b, 1, pos);
        }
    }
    if (n->kind == NK_QUANT) {
        CKind qk = (n->aux == Q_EXISTS) ? CK_EXISTS : CK_FORALL;
        Sym vnm = n->name;
        CId vty = tr_ast_ty(pcx, n->a);
        VarId vid = proof_cx_fresh_var(pcx);
        uint32_t saved = env ? env->n : 0;
        CId body, bvar0, body_db, kids[2];
        if (env)
            tr_env_push(env, NULL, vnm, vid, vty);
        body = tr_prop_node(pcx, n->b, env);
        if (env)
            env->n = saved;
        bvar0 = core_mk(c, CK_BVAR, vty, OP_NONE, 0, 0, NULL, 0, pos);
        body_db = core_subst(c, core_shift(c, body, 1, 0), vid, bvar0);
        kids[0] = vty;
        kids[1] = body_db;
        return core_mk(c, qk, prop_ty, OP_NONE, 0, vnm, kids, 2, pos);
    }
    /* Fallback: treat boolean expression as holds(e). */
    {
        CId b = tr_ast_expr(pcx, n, env);
        return core_mk(c, CK_HOLDS, prop_ty, OP_NONE, 0, 0, &b, 1, pos);
    }
}

CId tr_prop(ProofCx *pcx, const HirExpr *e, TrEnv *env) {
    Core *c = pcx->core;
    CId prop_ty = core_ty_prim(c, CTY_PROP);

    if (!e)
        return 0;
    if (e->ast)
        return tr_prop_node(pcx, e->ast, env);
    {
        CId b = tr_expr(pcx, e, FM_PROOF, env);
        return core_mk(c, CK_HOLDS, prop_ty, OP_NONE, 0, 0, &b, 1, e->pos);
    }
}
