#include "modes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "from_hir.h"
#include "codes.h"
#include "ssa_mut.h"
#include "syntax/ast.h"

/* True if Core node `id` contains a CK_OLD node. */
static bool has_old(Core *c, CId id) {
    const CNode *nd;
    uint32_t i;

    if (!id)
        return false;
    nd = core_get(c, id);
    if (!nd)
        return false;
    if (nd->k == CK_OLD)
        return true;
    for (i = 0; i < nd->n; i++) {
        if (has_old(c, nd->kid[i]))
            return true;
    }
    return false;
}

/* Strip CK_OLD wrappers to their inner expression (entry-state snapshot). */
static CId strip_old(Core *c, CId id) {
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd)
        return 0;
    if (nd->k == CK_OLD && nd->n >= 1)
        return strip_old(c, nd->kid[0]);
    if (nd->n == 0)
        return id;
    {
        CId stack_k[8];
        CId *kids = nd->n > 8 ? (CId *)xmalloc(nd->n * sizeof *kids) : stack_k;
        bool changed = false;
        CId res = id;
        for (i = 0; i < nd->n; i++) {
            kids[i] = strip_old(c, nd->kid[i]);
            if (kids[i] != nd->kid[i])
                changed = true;
        }
        if (changed)
            res = core_mk(c, nd->k, nd->ty, nd->op, nd->lit, nd->name, kids, nd->n, nd->at);
        if (kids != stack_k)
            free(kids);
        return res;
    }
}

/* Replace post-state occurrences of mut param `v` (outside CK_OLD) with `post_val`,
 * while resolving CK_OLD(v) to the entry-state variable `v`. */
static CId subst_mut_post(Core *c, CId id, VarId v, CId post_val) {
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd)
        return 0;
    if (nd->k == CK_OLD && nd->n >= 1)
        return strip_old(c, nd->kid[0]);
    if (nd->k == CK_VAR && (VarId)nd->lit == v)
        return post_val;
    if (nd->n == 0)
        return id;
    {
        CId stack_k[8];
        CId *kids = nd->n > 8 ? (CId *)xmalloc(nd->n * sizeof *kids) : stack_k;
        bool changed = false;
        CId res = id;
        for (i = 0; i < nd->n; i++) {
            kids[i] = subst_mut_post(c, nd->kid[i], v, post_val);
            if (kids[i] != nd->kid[i])
                changed = true;
        }
        if (changed)
            res = core_mk(c, nd->k, nd->ty, nd->op, nd->lit, nd->name, kids, nd->n, nd->at);
        if (kids != stack_k)
            free(kids);
        return res;
    }
}

static Sym make_ensures_sym(ProofCx *pcx, Sym fn_name, uint32_t idx) {
    const char *base = (fn_name && pcx->in) ? intern_str(pcx->in, fn_name, NULL) : "fn";
    char buf[128];

    snprintf(buf, sizeof buf, "%s$ensures_%u", base ? base : "fn", idx);
    return intern(pcx->in, buf, strlen(buf));
}

static bool resolve_refine_ty(const HirTy *ht, const HirTy **out_ref,
                              const HirDef **out_alias, const HirTy **out_app) {
    int depth = 0;

    if (out_alias) *out_alias = NULL;
    if (out_app) *out_app = NULL;
    while (ht && depth++ < 16) {
        if (ht->kind == HT_REFINE) {
            if (out_ref) *out_ref = ht;
            return true;
        }
        if (ht->kind == HT_NAME && ht->def && ht->def->kind == DK_ALIAS &&
            ht->def->as.alias.target) {
            if (out_alias && !*out_alias) {
                *out_alias = ht->def;
                if (out_app) *out_app = ht;
            }
            ht = ht->def->as.alias.target;
            continue;
        }
        break;
    }
    return false;
}

static const Node *param_struct_inv(const HirDef *p) {
    const Type *t = p ? ty_prune(p->ty) : NULL;

    if (!t)
        return NULL;
    if (t->kind == TY_REF || t->kind == TY_MUT)
        t = ty_prune(t->elem);
    if (t && t->kind == TY_ADT && t->decl) {
        const HirDef *ad = (const HirDef *)t->decl;
        if (ad->kind == DK_STRUCT)
            return ad->as.agg.inv_ast;
    }
    return NULL;
}

static CId translate_refine_pred(ProofCx *pcx, const HirTy *ref_ty,
                                 const HirDef *alias_def, const HirTy *app_ty,
                                 VarId target_var, CId target_cty,
                                 TrEnv *env) {
    uint32_t saved = env->n;
    CId pred;
    VarId alias_vids[8];
    CId alias_vals[8];
    uint32_t nalias = 0;

    if (!ref_ty || !ref_ty->ast || !ref_ty->ast->b)
        return 0;
    if (alias_def && app_ty) {
        uint32_t ng = alias_def->as.alias.gen.params.n;
        for (uint32_t gi = 0; gi < ng && gi < app_ty->args.n && nalias < 8; gi++) {
            const HirDef *gp = alias_def->as.alias.gen.params.v[gi];
            const HirTy *ga = app_ty->args.v[gi];
            if (!gp || gp->kind != DK_CPARAM || !ga)
                continue;
            const Node *arg_ast = ga->expr ? ga->expr->ast : ga->ast;
            if (!arg_ast)
                continue;
            CId av = proof_ast_expr(pcx, arg_ast, FM_CONTRACT, env);
            if (!av)
                continue;
            VarId gv = proof_cx_fresh_var(pcx);
            tr_env_push(env, gp, gp->name, gv, core_ty_int(pcx->core, 64, false));
            alias_vids[nalias] = gv;
            alias_vals[nalias] = av;
            nalias++;
        }
    }
    if (ref_ty->refine_var)
        tr_env_push(env, NULL, ref_ty->refine_var, target_var, target_cty);
    pred = proof_ast_expr(pcx, ref_ty->ast->b, FM_CONTRACT, env);
    env->n = saved;
    for (uint32_t ai = 0; ai < nalias; ai++)
        pred = core_subst(pcx->core, pred, alias_vids[ai], alias_vals[ai]);
    return pred;
}

static bool fn_has_refinements(const HirDef *d) {
    if (!d)
        return false;
    if (resolve_refine_ty(d->as.fn.ret, NULL, NULL, NULL))
        return true;
    for (uint32_t j = 0; j < d->as.fn.params.n; j++) {
        const HirDef *p = d->as.fn.params.v[j];
        if (!p || p->kind != DK_PARAM)
            continue;
        if (resolve_refine_ty(p->as.local.ty, NULL, NULL, NULL))
            return true;
        if (param_struct_inv(p))
            return true;
    }
    return false;
}

void collect_contracts(ProofCx *pcx, const struct HirUnit *unit) {
    uint32_t i, j, k;

    if (!pcx || !unit)
        return;

    for (i = 0; i < unit->items.n; i++) {
        const HirDef *d = unit->items.v[i];
        const Node *fn_ast;
        TrEnv env;
        VarId *pvars = NULL;
        Sym *pnames = NULL;
        CId *ptys = NULL;
        uint32_t np = 0;
        CId req_buf[16];
        uint32_t nreqs = 0;
        uint32_t ens_idx = 0;

        if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
            continue;
        fn_ast = d->ast;
        if (!fn_ast || fn_ast->kind != NK_FN)
            continue;
        if (fn_ast->list2.n == 0 && !fn_has_refinements(d))
            continue;

        tr_env_init(&env, d->name);
        np = d->as.fn.params.n;
        if (np > 0) {
            pvars  = (VarId *)arena_alloc(pcx->ar, np * sizeof(VarId));
            pnames = (Sym *)arena_alloc(pcx->ar, np * sizeof(Sym));
            ptys   = (CId *)arena_alloc(pcx->ar, np * sizeof(CId));
            for (j = 0; j < np; j++) {
                const HirDef *p = d->as.fn.params.v[j];
                pvars[j]  = proof_cx_fresh_var(pcx);
                pnames[j] = p ? p->name : 0;
                ptys[j]   = (p && p->ty)
                          ? tr_type(pcx, p->ty, FM_CONTRACT, d->name, p->pos)
                          : core_ty_int(pcx->core, 32, true);
                tr_env_push(&env, p, pnames[j], pvars[j], ptys[j]);
            }
        }

        /* Collect refinement predicates and struct invariants from parameters as requires clauses. */
        for (j = 0; j < np && nreqs < 16; j++) {
            const HirDef *p = d->as.fn.params.v[j];
            const HirTy *ref_ty = NULL, *app_ty = NULL;
            const HirDef *alias_def = NULL;
            const Node *sinv;

            if (!p || p->kind != DK_PARAM)
                continue;
            if (resolve_refine_ty(p->as.local.ty, &ref_ty, &alias_def, &app_ty)) {
                CId rc = translate_refine_pred(pcx, ref_ty, alias_def, app_ty,
                                               pvars[j], ptys[j], &env);
                if (rc)
                    req_buf[nreqs++] = rc;
            }
            sinv = param_struct_inv(p);
            if (sinv && nreqs < 16) {
                uint32_t saved = env.n;
                Sym self_sym = intern(pcx->in, "self", 4);
                tr_env_push(&env, NULL, self_sym, pvars[j], ptys[j]);
                CId ic = proof_ast_expr(pcx, sinv, FM_CONTRACT, &env);
                env.n = saved;
                if (ic)
                    req_buf[nreqs++] = ic;
            }
        }

        /* First pass over contracts: collect all requires(...) clauses. */
        for (j = 0; j < fn_ast->list2.n; j++) {
            const Node *cn = fn_ast->list2.v[j];
            if (!cn || cn->kind != NK_CONTRACT || cn->aux != CT_REQUIRES)
                continue;
            if (nreqs < 16) {
                CId rc = proof_ast_expr(pcx, cn->a, FM_CONTRACT, &env);
                if (has_old(pcx->core, rc) && pcx->dg)
                    diag_add(pcx->dg, SEV_ERROR, E_510, node_pos(cn),
                             "old(...) is only allowed in ensures clauses");
                req_buf[nreqs++] = rc;
            }
        }
        if (nreqs > 0) {
            FnReq *fr = proof_cx_add_fn_req(pcx, d->name);
            fr->params = pvars;
            fr->pnames = pnames;
            fr->ptys   = ptys;
            fr->np     = np;
            fr->reqs   = (CId *)arena_alloc(pcx->ar, nreqs * sizeof(CId));
            memcpy(fr->reqs, req_buf, nreqs * sizeof(CId));
            fr->nreqs  = nreqs;
            fr->at     = d->pos;
        }

        /* Second pass over contracts: create obligations for ensures(...) clauses. */
        for (j = 0; j < fn_ast->list2.n; j++) {
            const Node *cn = fn_ast->list2.v[j];
            const Node *by_node = NULL;
            const Node *cl;
            Obl *obl;
            Sym proof_fn = 0;
            Sym ret_sym = 0;
            const Node *body_ast = NULL;
            CFn *cfn = proof_cx_find_fn(pcx, d->name);
            bool use_ssa = false;
            CId call_expr, body_core, prop;
            CId *arg_vars = NULL;

            if (!cn || cn->kind != NK_CONTRACT || cn->aux != CT_ENSURES)
                continue;
            if (j + 1 < fn_ast->list2.n && fn_ast->list2.v[j + 1] &&
                fn_ast->list2.v[j + 1]->kind == NK_CONTRACT &&
                fn_ast->list2.v[j + 1]->aux == CT_BY) {
                by_node = fn_ast->list2.v[j + 1]->a;
            }

            obl = proof_cx_add_obl(pcx);
            obl->origin = OR_ENSURES;
            obl->name = make_ensures_sym(pcx, d->name, ens_idx++);
            obl->qname = proof_make_qname(pcx, unit, obl->name);
            obl->at = node_pos(cn);
            obl->src = d;
            obl->np = np;
            obl->params = pvars;
            obl->pnames = pnames;
            obl->ptys   = ptys;

            if (by_node) {
                obl->mode = proof_parse_discharge(pcx, by_node, &obl->domain, &obl->reason, &proof_fn);
            } else {
                obl->mode = MD_RUNTIME;
            }
            obl->main_only = (obl->mode == MD_PROOF) ? 1 : 0;

            /* If pure `mut` function is discharged `by proof`, lower it via SSA
             * state-passing (old-and-mut-contracts §2.2). */
            if (obl->mode == MD_PROOF && cfn && fn_has_mut_params(cfn)) {
                CFn *ssa = ssa_lower_mut_fn(pcx, cfn);
                if (ssa) {
                    proof_cx_add_fn(pcx, ssa);
                    cfn = ssa;
                    use_ssa = true;
                }
            }

            /* Extract closure parameter (result binder `r`) and body from ensures((r) =>...). */
            cl = cn->a;
            if (cl && cl->kind == NK_CLOSURE) {
                if (cl->list.n > 0 && cl->list.v[0])
                    ret_sym = cl->list.v[0]->name;
                body_ast = cl->b;
            } else {
                body_ast = cl;
            }

            /* Build call expression f(p0,..., pn-1). */
            if (np > 0) {
                arg_vars = (CId *)xmalloc(np * sizeof *arg_vars);
                for (k = 0; k < np; k++)
                    arg_vars[k] = core_mk(pcx->core, CK_VAR, ptys[k], OP_NONE, pvars[k], pnames[k], NULL, 0, obl->at);
            }
            call_expr = core_mk(pcx->core, CK_CALL,
                                cfn ? cfn->ret : core_ty_prim(pcx->core, CTY_UNIT),
                                OP_NONE, 0, d->name, arg_vars, np, obl->at);
            free(arg_vars);

            /* Translate ensures body with `r` bound to a fresh var, then substitute
             * `r -> call_expr` (or `call_expr.0` for SSA mut tuple return). */
            {
                uint32_t saved_env = env.n;
                VarId r_vid = 0;
                CId r_val = use_ssa
                          ? core_mk(pcx->core, CK_FIELD, 0, OP_NONE, 0, 0, &call_expr, 1, obl->at)
                          : call_expr;
                if (ret_sym) {
                    r_vid = proof_cx_fresh_var(pcx);
                    tr_env_push(&env, NULL, ret_sym, r_vid, cfn ? cfn->ret : 0);
                }
                body_core = proof_ast_expr(pcx, body_ast,
                                           obl->mode == MD_RUNTIME ? FM_CONTRACT : FM_PROOF,
                                           &env);
                env.n = saved_env;
                if (r_vid)
                    body_core = core_subst(pcx->core, body_core, r_vid, r_val);
            }

            /* In SSA mode for `mut` functions, map post-state mut params to
             * tuple projections `call_expr.(1 + m)` and `old(x)` to input `x`. */
            if (use_ssa && d->as.fn.params.n == np) {
                uint32_t mut_idx = 0;
                for (k = 0; k < np; k++) {
                    const HirDef *p = d->as.fn.params.v[k];
                    if (p && p->ty && p->ty->kind == TY_MUT) {
                        CId proj = core_mk(pcx->core, CK_FIELD, ptys[k], OP_NONE,
                                           1u + mut_idx, 0, &call_expr, 1, obl->at);
                        body_core = subst_mut_post(pcx->core, body_core, pvars[k], proj);
                        mut_idx++;
                    }
                }
            } else if (obl->mode != MD_RUNTIME) {
                body_core = strip_old(pcx->core, body_core);
            }

            prop = core_mk(pcx->core, CK_HOLDS, core_ty_prim(pcx->core, CTY_PROP),
                           OP_NONE, 0, 0, &body_core, 1, obl->at);

            /* Prefix requires(...) clauses as implication hypotheses. */
            for (k = nreqs; k > 0; k--) {
                CId h = core_mk(pcx->core, CK_HOLDS, core_ty_prim(pcx->core, CTY_PROP),
                                OP_NONE, 0, 0, &req_buf[k - 1], 1, obl->at);
                CId ik[2] = { h, prop };
                prop = core_mk(pcx->core, CK_IMPL, core_ty_prim(pcx->core, CTY_PROP),
                               OP_NONE, 0, 0, ik, 2, obl->at);
            }

            obl->prop = prop;
            if (obl->mode == MD_PROOF)
                obl->proof = proof_build_proof_term(pcx, unit, proof_fn, obl->prop, obl->at);
        }

        tr_env_free(&env);
    }
}
