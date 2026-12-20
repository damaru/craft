#include "from_hir.h"

#include <stdlib.h>

CId tr_pat(ProofCx *pcx, const HirPat *p, TrEnv *env) {
    Core *c = pcx->core;
    uint32_t i;

    if (!p)
        return core_mk(c, CK_PAT_WILD, 0, OP_NONE, 0, 0, NULL, 0, (Pos){ 0, 0 });

    switch ((HirPatKind)p->kind) {
    case HP_WILD:
        return core_mk(c, CK_PAT_WILD, 0, OP_NONE, 0, 0, NULL, 0, p->pos);

    case HP_BIND: {
        CId ty = p->ty ? tr_type(pcx, p->ty, FM_PROOF, env ? env->cur_fn : 0, p->pos) : 0;
        VarId vid = proof_cx_fresh_var(pcx);
        Sym nm = p->def ? p->def->name : 0;
        if (env)
            tr_env_push(env, p->def, nm, vid, ty);
        return core_mk(c, CK_PAT_VAR, ty, OP_NONE, vid, nm, NULL, 0, p->pos);
    }

    case HP_LIT: {
        CId lit = tr_expr(pcx, p->lit, FM_PROOF, env);
        return core_mk(c, CK_PAT_LIT, 0, OP_NONE, 0, 0, &lit, 1, p->pos);
    }

    case HP_VARIANT: {
        CId stack_k[16] = { 0 };
        CId *kids = p->n > 16 ? (CId *)xmalloc(p->n * sizeof *kids) : stack_k;
        uint64_t disc = 0;
        Sym vnm = 0;
        CId res;
        if (p->def) {
            vnm = p->def->name;
            disc = p->def->as.variant.has_disc
                 ? p->def->as.variant.disc
                 : (uint64_t)p->def->as.variant.tag;
        }
        for (i = 0; i < p->n; i++)
            kids[i] = tr_pat(pcx, p->kids[i], env);
        res = core_mk(c, CK_PAT_VARIANT, 0, OP_NONE, disc, vnm, kids, p->n, p->pos);
        if (kids != stack_k) free(kids);
        return res;
    }

    case HP_TUPLE: {
        CId stack_k[16] = { 0 };
        CId *kids = p->n > 16 ? (CId *)xmalloc(p->n * sizeof *kids) : stack_k;
        CId res;
        for (i = 0; i < p->n; i++)
            kids[i] = tr_pat(pcx, p->kids[i], env);
        res = core_mk(c, CK_PAT_TUPLE, 0, OP_NONE, 0, 0, kids, p->n, p->pos);
        if (kids != stack_k) free(kids);
        return res;
    }

    default:
        return core_mk(c, CK_PAT_WILD, 0, OP_NONE, 0, 0, NULL, 0, p->pos);
    }
}
