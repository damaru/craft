#include "from_hir.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "syntax/ast.h"

static const char *sym_str_of(const ProofCx *pcx, Sym s) {
    if (!s || !pcx || !pcx->in)
        return "";
    {
        const char *t = intern_str(pcx->in, s, NULL);
        return t ? t : "";
    }
}

static Mode parse_discharge_mode(const ProofCx *pcx, const Node *disch,
                                 const char **out_domain, const char **out_reason) {
    const char *nm;

    if (out_domain) *out_domain = NULL;
    if (out_reason) *out_reason = NULL;
    if (!disch)
        return MD_PROOF;
    switch ((DischargeKind)disch->aux) {
    case DIS_ASSUME:
        if (out_reason && disch->a && disch->a->name)
            *out_reason = sym_str_of(pcx, disch->a->name);
        return MD_ASSUME;
    case DIS_TEST:
        if (out_domain && disch->a) {
            if (disch->a->aux == DOM_ALL)
                *out_domain = "all()";
            else if (disch->a->aux == DOM_SAMPLE)
                *out_domain = "sample";
            else
                *out_domain = "range";
        }
        return MD_TEST;
    case DIS_CHECK:
        if (out_reason && disch->name)
            *out_reason = sym_str_of(pcx, disch->name);
        return MD_CHECK;
    case DIS_PROOF:
        return MD_PROOF;
    default:
        break;
    }
    nm = sym_str_of(pcx, disch->name);
    if (strcmp(nm, "axiom") == 0) {
        if (out_reason && disch->a && disch->a->name)
            *out_reason = sym_str_of(pcx, disch->a->name);
        return MD_AXIOM;
    }
    return MD_PROOF;
}

static CId law_param_ty(ProofCx *pcx, const Node *ty_node) {
    const char *nm;

    if (!ty_node)
        return core_ty_int(pcx->core, 32, true);
    nm = sym_str_of(pcx, ty_node->name);
    if (strcmp(nm, "bool") == 0)  return core_ty_prim(pcx->core, CTY_BOOL);
    if (strcmp(nm, "char") == 0)  return core_ty_prim(pcx->core, CTY_CHAR);
    if (strcmp(nm, "u8") == 0)    return core_ty_int(pcx->core, 8, false);
    if (strcmp(nm, "u16") == 0)   return core_ty_int(pcx->core, 16, false);
    if (strcmp(nm, "u32") == 0)   return core_ty_int(pcx->core, 32, false);
    if (strcmp(nm, "u64") == 0)   return core_ty_int(pcx->core, 64, false);
    if (strcmp(nm, "i8") == 0)    return core_ty_int(pcx->core, 8, true);
    if (strcmp(nm, "i16") == 0)   return core_ty_int(pcx->core, 16, true);
    if (strcmp(nm, "i32") == 0)   return core_ty_int(pcx->core, 32, true);
    if (strcmp(nm, "i64") == 0)   return core_ty_int(pcx->core, 64, true);
    if (strcmp(nm, "usize") == 0) return core_ty_int(pcx->core, pcx->tgt.usize_bits, false);
    if (strcmp(nm, "isize") == 0) return core_ty_int(pcx->core, pcx->tgt.isize_bits, true);
    return core_ty_int(pcx->core, 32, true);
}

static const char *make_qname(ProofCx *pcx, const HirUnit *unit, Sym name) {
    const char *path = (unit && unit->mod && unit->mod->path) ? unit->mod->path : "<unit>";
    const char *nm = sym_str_of(pcx, name);
    size_t len = strlen(path) + 2 + strlen(nm) + 1;
    char *buf = (char *)arena_alloc(pcx->ar, len);

    snprintf(buf, len, "%s::%s", path, nm);
    return buf;
}

void collect_laws(ProofCx *pcx, const HirUnit *unit) {
    uint32_t i, j;

    if (!pcx || !unit)
        return;

    /* Pass 1: translate admissible pure functions in the unit into Core CFn
     * so laws can unfold/evaluate them. */
    for (i = 0; i < unit->items.n; i++) {
        const HirDef *d = unit->items.v[i];
        if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
            continue;
        if (d->flags & (DF_UNSAFE | DF_FOREIGN | DF_DIVERGES | DF_COMPTIME_ONLY))
            continue;
        (void)tr_fn(pcx, d, FM_TEST);
    }

    /* Pass 2: collect DK_LAW items into Obl records. */
    for (i = 0; i < unit->items.n; i++) {
        const HirDef *d = unit->items.v[i];
        Obl *obl;
        TrEnv env;
        const Node *ast;

        if (!d || d->kind != DK_LAW)
            continue;

        obl = proof_cx_add_obl(pcx);
        obl->origin = OR_LAW;
        obl->name = d->name;
        obl->qname = make_qname(pcx, unit, d->name);
        obl->at = d->pos;
        obl->src = d;

        ast = d->ast;
        obl->mode = parse_discharge_mode(pcx, ast ? ast->b : NULL, &obl->domain, &obl->reason);
        obl->main_only = (obl->mode == MD_PROOF) ? 1 : 0;

        tr_env_init(&env, d->name);
        if (ast && ast->list.n > 0) {
            obl->np = ast->list.n;
            obl->params = (VarId *)arena_alloc(pcx->ar, obl->np * sizeof(VarId));
            obl->pnames = (Sym *)arena_alloc(pcx->ar, obl->np * sizeof(Sym));
            obl->ptys   = (CId *)arena_alloc(pcx->ar, obl->np * sizeof(CId));
            for (j = 0; j < obl->np; j++) {
                const Node *pn = ast->list.v[j];
                obl->params[j] = proof_cx_fresh_var(pcx);
                obl->pnames[j] = pn ? pn->name : 0;
                obl->ptys[j]   = law_param_ty(pcx, pn ? pn->a : NULL);
                tr_env_push(&env, NULL, obl->pnames[j], obl->params[j], obl->ptys[j]);
            }
        }
        obl->prop = tr_prop_node(pcx, d->as.law.prop ? d->as.law.prop : (ast ? ast->a : NULL), &env);
        tr_env_free(&env);
    }
}
