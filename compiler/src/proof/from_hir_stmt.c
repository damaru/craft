#include "from_hir.h"

#include <stdlib.h>

#include "codes.h"
#include "syntax/ast.h"

static CId tr_block(ProofCx *pcx, const HirBlock *blk, FromMode m, TrEnv *env) {
    Core *c = pcx->core;
    uint32_t n = 0, i;
    CId *kids = NULL;
    CId res;

    if (!blk)
        return core_mk(c, CK_BLOCK, 0, OP_NONE, 0, 0, NULL, 0, (Pos){ 0, 0 });
    n = blk->stmts.n + (blk->tail ? 1u : 0u);
    if (n > 0)
        kids = (CId *)xmalloc(n * sizeof *kids);
    for (i = 0; i < blk->stmts.n; i++)
        kids[i] = tr_stmt(pcx, blk->stmts.v[i], m, env);
    if (blk->tail)
        kids[blk->stmts.n] = tr_expr(pcx, blk->tail, m, env);
    res = core_mk(c, CK_BLOCK, 0, OP_NONE, 0, 0, kids, n, blk->pos);
    free(kids);
    return res;
}

static COp assign_to_bin(uint32_t op) {
    switch ((AssignOp)op) {
    case AS_ADD: return OP_ADD;
    case AS_SUB: return OP_SUB;
    case AS_MUL: return OP_MUL;
    case AS_DIV: return OP_DIV;
    case AS_REM: return OP_REM;
    case AS_AND: return OP_BAND;
    case AS_OR:  return OP_BOR;
    case AS_XOR: return OP_BXOR;
    case AS_SHL: return OP_SHL;
    case AS_SHR: return OP_SHR;
    default:     return OP_NONE;
    }
}

CId tr_stmt(ProofCx *pcx, const HirStmt *s, FromMode m, TrEnv *env) {
    Core *c = pcx->core;

    if (!s)
        return 0;

    switch ((HirStmtKind)s->kind) {
    case HS_EXPR:
        return tr_expr(pcx, s->e, m, env);

    case HS_LET: {
        CId init = s->init ? tr_expr(pcx, s->init, m, env) : 0;
        const HirDef *vd = s->def ? s->def : (s->pat ? s->pat->def : NULL);
        const Type *vt = vd ? vd->ty : (s->ty ? s->ty->ty : (s->init ? s->init->ty : NULL));
        CId ty = vt ? tr_type(pcx, vt, m, env ? env->cur_fn : 0, s->pos) : 0;
        VarId vid = proof_cx_fresh_var(pcx);
        Sym nm = vd ? vd->name : 0;
        if (env)
            tr_env_push(env, vd, nm, vid, ty);
        return core_mk(c, CK_VARDECL, ty, OP_NONE, vid, nm, &init, init ? 1 : 0, s->pos);
    }

    case HS_ASSIGN: {
        CId lhs = tr_expr(pcx, s->e, m, env);
        CId rhs = tr_expr(pcx, s->init, m, env);
        COp bop = assign_to_bin(s->op);
        if (bop != OP_NONE) {
            CId pk[2] = { lhs, rhs };
            CId lty = lhs ? core_get(c, lhs)->ty : 0;
            rhs = core_mk(c, CK_PRIM, lty, bop, 0, 0, pk, 2, s->pos);
        }
        {
            CId ak[2] = { lhs, rhs };
            return core_mk(c, CK_ASSIGN, 0, OP_NONE, 0, 0, ak, 2, s->pos);
        }
    }

    case HS_RETURN: {
        CId val = s->e ? tr_expr(pcx, s->e, m, env) : 0;
        return core_mk(c, CK_RETURN, 0, OP_NONE, 0, 0, &val, val ? 1 : 0, s->pos);
    }

    case HS_IF: {
        CId cond = tr_expr(pcx, s->e, m, env);
        CId thn = tr_block(pcx, s->then, m, env);
        CId els = s->els ? tr_block(pcx, s->els, m, env) : 0;
        CId ik[3] = { cond, thn, els };
        return core_mk(c, CK_IF, 0, OP_NONE, 0, 0, ik, els ? 3 : 2, s->pos);
    }

    case HS_WHILE: {
        CId cond = tr_expr(pcx, s->e, m, env);
        CId dec = (s->ast && s->ast->e) ? proof_ast_expr(pcx, s->ast->e, m, env) : 0;
        CId body = tr_block(pcx, s->then, m, env);
        CId wk[3] = { cond, dec, body };
        return core_mk(c, CK_WHILE, 0, OP_NONE, 0, 0, wk, 3, s->pos);
    }

    case HS_FOR: {
        CId body = tr_block(pcx, s->then, m, env);
        if (s->e) {
            CId cond = tr_expr(pcx, s->e, m, env);
            CId dec = (s->ast && s->ast->e) ? proof_ast_expr(pcx, s->ast->e, m, env) : 0;
            CId wk[3] = { cond, dec, body };
            return core_mk(c, CK_WHILE, 0, OP_NONE, 0, 0, wk, 3, s->pos);
        }
        return body;
    }

    case HS_MATCH:
        return tr_expr(pcx, s->e, m, env);

    case HS_BREAK:
        return core_mk(c, CK_BREAK, 0, OP_NONE, 0, 0, NULL, 0, s->pos);

    case HS_CONTINUE:
        return core_mk(c, CK_CONTINUE, 0, OP_NONE, 0, 0, NULL, 0, s->pos);

    case HS_BLOCK:
        return tr_block(pcx, s->then, m, env);

    case HS_UNSAFE:
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, s->pos,
                     "`unsafe` block is not admissible in proofs or contracts (rules.md C.5)");
        }
        return 0;

    default:
        return 0;
    }
}
