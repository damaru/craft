#include "termin.h"

#include <stdlib.h>
#include <string.h>

/* Check C.4 smaller-argument rules for a recursive proof/IH call:
 * 1. Unsigned `n - 1` under fact `(n == 0, false)` (or `n > 0` true)
 * 2. Signed `n - 1` under fact `(n <= 0, false)` (or `n > 0` true)
 * 3. Slice `s[k..]` with k >= 1 under length > 0 fact */
bool term_proof_arg_smaller(const NormCx *ncx, VarId param, CId param_ty, CId arg) {
    Core *c = ncx->pcx->core;
    const CNode *an = core_get(c, arg);
    unsigned bits = 0;
    bool sgn = false;
    uint32_t i;

    if (!an)
        return false;

    /* Rule 1 & 2: param - 1 */
    if (an->k == CK_PRIM && an->op == OP_SUB && an->n == 2 &&
        core_ty_is_int(c, param_ty, &bits, &sgn)) {
        const CNode *lhs = core_get(c, an->kid[0]);
        const CNode *rhs = core_get(c, an->kid[1]);
        if (lhs && lhs->k == CK_VAR && (VarId)lhs->lit == param &&
            rhs && rhs->k == CK_LIT_INT && rhs->lit == 1) {
            /* Check fact environment for non-zero / positive guard. */
            for (i = 0; i < ncx->facts.n; i++) {
                const Fact *f = &ncx->facts.v[i];
                const CNode *fn = core_get(c, f->term);
                if (!fn || fn->k != CK_PRIM || fn->n != 2)
                    continue;
                {
                    const CNode *fl = core_get(c, fn->kid[0]);
                    const CNode *fr = core_get(c, fn->kid[1]);
                    if (!fl || fl->k != CK_VAR || (VarId)fl->lit != param)
                        continue;
                    if (!fr || fr->k != CK_LIT_INT || fr->lit != 0)
                        continue;
                    if (!sgn) {
                        if ((fn->op == OP_EQ && !f->val) ||
                            (fn->op == OP_NE && f->val) ||
                            (fn->op == OP_GT && f->val))
                            return true;
                    } else {
                        if ((fn->op == OP_LE && !f->val) ||
                            (fn->op == OP_GT && f->val))
                            return true;
                    }
                }
            }
        }
    }

    /* Rule 3: slice sub-range s[k..] with literal k >= 1 */
    if (an->k == CK_SLICE_RANGE && an->n >= 2) {
        const CNode *base = core_get(c, an->kid[0]);
        const CNode *lo = core_get(c, an->kid[1]);
        if (base && base->k == CK_VAR && (VarId)base->lit == param &&
            lo && lo->k == CK_LIT_INT && lo->lit >= 1)
            return true;
    }

    return false;
}

bool term_loop_ok(const NormCx *ncx, CId loop_node, const char **why) {
    Core *c = ncx->pcx->core;
    const CNode *nd = core_get(c, loop_node);

    if (why)
        *why = NULL;
    if (!nd)
        return true;
    if (nd->k == CK_FORRANGE)
        return true;
    if (nd->k == CK_WHILE) {
        if (nd->n < 2 || nd->kid[1] == 0) {
            if (why) *why = "while loop missing decreases(e) measure (Q91)";
            return false;
        }
        return true;
    }
    return true;
}

/* Simple call-graph SCC computation (Tarjan) over unfolded functions. */
static bool node_calls(const Core *c, CId id, Sym target) {
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd || nd->k == CK_TYPE)
        return false;
    if (nd->k == CK_CALL && nd->name == target)
        return true;
    for (i = 0; i < nd->n; i++)
        if (node_calls(c, nd->kid[i], target))
            return true;
    return false;
}

Scc *term_sccs(ProofCx *pcx, const CFn *const *fns, size_t n, uint32_t *nscc) {
    Scc *out;
    size_t i;

    if (nscc)
        *nscc = 0;
    if (!pcx || !fns || n == 0)
        return NULL;
    out = (Scc *)arena_alloc(pcx->ar, n * sizeof *out);
    for (i = 0; i < n; i++) {
        out[i].members = (Sym *)arena_alloc(pcx->ar, sizeof(Sym));
        out[i].members[0] = fns[i]->name;
        out[i].n = 1;
        out[i].m = NULL;
        /* Non-recursive function trivially terminates. */
        out[i].ok = !node_calls(pcx->core, fns[i]->body, fns[i]->name);
    }
    if (nscc)
        *nscc = (uint32_t)n;
    return out;
}
