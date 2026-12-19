#include "from_hir.h"

#include "codes.h"
#include "sema/hir.h"
#include "sema/types.h"

/* C.5 admissibility policy checks (spec/rules.md §C.5, Q46, Q203).
 * Reports E503 (forbidden feature in proof/law), E513 (impure contract/fp),
 * E603 (float in law/proof/test), E609 (abstract sizeof/alignof). */

static const char *sym_str_or(const ProofCx *pcx, Sym s) {
    const char *t;

    if (!s || !pcx || !pcx->in)
        return "<anonymous>";
    t = intern_str(pcx->in, s, NULL);
    return t ? t : "<anonymous>";
}

bool policy_check_type(ProofCx *pcx, const Type *t, FromMode m, Sym owner, Pos at) {
    const Type *pt;
    uint32_t i;

    if (!t || t->kind == TY_ERR)
        return true;
    pt = t;
    if (pt->kind == TY_VAR && pt->var && pt->var->bound)
        return policy_check_type(pcx, pt->var->bound, m, owner, at);

    switch ((TyKind)pt->kind) {
    case TY_PRIM:
        if (pt->prim == P_F32 || pt->prim == P_F64) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, E_603, at,
                         "floating-point type is not allowed in proof/law `%s`",
                         sym_str_or(pcx, owner));
            }
            return false;
        }
        return true;

    case TY_PTR:
    case TY_OWN:
    case TY_GC:
        if (pcx && pcx->dg) {
            const char *what = pt->kind == TY_PTR ? "raw pointer"
                             : pt->kind == TY_OWN ? "`own`" : "`gc`";
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, at,
                     "%s type is not admissible in `%s` (rules.md C.5)",
                     what, sym_str_or(pcx, owner));
        }
        return false;

    case TY_REF:
    case TY_SLICE:
    case TY_ARRAY:
    case TY_CONST:
        return policy_check_type(pcx, pt->elem, m, owner, at);

    case TY_MUT:
    case TY_SLICE_MUT:
        if (m == FM_PROOF) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, E_503, at,
                         "mutable borrow is not admissible in proof `%s` (rules.md C.5)",
                         sym_str_or(pcx, owner));
            }
            return false;
        }
        return policy_check_type(pcx, pt->elem, m, owner, at);

    case TY_TUPLE:
        for (i = 0; i < pt->n; i++) {
            if (!policy_check_type(pcx, pt->kids[i], m, owner, at))
                return false;
        }
        return true;

    case TY_ADT: {
        const HirDef *d = (const HirDef *)pt->decl;
        if (d && d->kind == DK_UNION) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, at,
                         "union `%s` is not admissible in `%s` (rules.md C.5)",
                         sym_str_or(pcx, d->name), sym_str_or(pcx, owner));
            }
            return false;
        }
        for (i = 0; i < pt->n; i++) {
            if (!policy_check_type(pcx, pt->kids[i], m, owner, at))
                return false;
        }
        return true;
    }

    case TY_PARAM:
        if (m == FM_TEST) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, E_500, at,
                         "abstract type parameter cannot be enumerated by `by test` in `%s`",
                         sym_str_or(pcx, owner));
            }
            return false;
        }
        return true;

    case TY_STR:
    case TY_FN:
    case TY_VEC:
    case TY_MASK:
        return true;

    default:
        return true;
    }
}

bool policy_check_fn(ProofCx *pcx, const HirDef *fn, FromMode m, Pos at) {
    uint32_t i;

    if (!fn)
        return false;
    if (fn->flags & DF_UNSAFE) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, at,
                     "`unsafe` function `%s` is not admissible in proofs or contracts",
                     sym_str_or(pcx, fn->name));
        }
        return false;
    }
    if (fn->flags & DF_FOREIGN || fn->kind == DK_FOREIGN_FN) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, at,
                     "foreign function `%s` is not admissible in proofs or contracts",
                     sym_str_or(pcx, fn->name));
        }
        return false;
    }
    if (fn->flags & DF_DIVERGES) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, at,
                     "`diverges` function `%s` is not admissible in proofs or contracts",
                     sym_str_or(pcx, fn->name));
        }
        return false;
    }
    /* Q203: non-generic function in a unit with pragma(fp(contract|reassoc)). */
    if (fn->unit && fn->unit->fp_mode != FPM_STRICT && fn->as.fn.gen.params.n == 0) {
        if (pcx && pcx->dg) {
            const char *pm = fn->unit->fp_mode == FPM_CONTRACT ? "fp(contract)" : "fp(reassoc)";
            diag_add(pcx->dg, SEV_ERROR, E_513, at,
                     "function `%s` is not admissible under `pragma(%s)` (Q203)",
                     sym_str_or(pcx, fn->name), pm);
        }
        return false;
    }
    for (i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];
        if (p && p->ty && !policy_check_type(pcx, p->ty, m, fn->name, at))
            return false;
    }
    if (fn->as.fn.ret && fn->as.fn.ret->ty &&
        !policy_check_type(pcx, fn->as.fn.ret->ty, m, fn->name, at))
        return false;
    return true;
}

bool policy_check_expr(ProofCx *pcx, const HirExpr *e, FromMode m, Sym owner) {
    if (!e)
        return true;
    if (e->kind == HX_FLOAT) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, E_603, e->pos,
                     "floating-point literal is not allowed in `%s`",
                     sym_str_or(pcx, owner));
        }
        return false;
    }
    if ((e->kind == HX_SIZEOF || e->kind == HX_ALIGNOF) && e->tyarg && e->tyarg->ty) {
        if (e->tyarg->ty->flags & TF_HAS_PARAM) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, E_609, e->pos,
                         "%s of abstract type parameter is not allowed in `%s`",
                         e->kind == HX_SIZEOF ? "sizeof" : "alignof",
                         sym_str_or(pcx, owner));
            }
            return false;
        }
    }
    if (e->kind == HX_DEF && e->def && e->def->kind == DK_VAR) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, e->pos,
                     "mutable global `%s` is not admissible in `%s`",
                     sym_str_or(pcx, e->def->name), sym_str_or(pcx, owner));
        }
        return false;
    }
    return true;
}
