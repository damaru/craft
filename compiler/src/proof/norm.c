#include "norm.h"

#include <stdlib.h>
#include <string.h>

#include "intops.h"

void norm_cx_init(NormCx *ncx, ProofCx *pcx, const CFn *const *fns, size_t nfns, AssumeSet *deps) {
    memset(ncx, 0, sizeof *ncx);
    ncx->pcx = pcx;
    ncx->fns = fns;
    ncx->nfns = nfns;
    ncx->deps = deps;
}

void norm_cx_free(NormCx *ncx) {
    if (!ncx)
        return;
    free(ncx->facts.v);
    ncx->facts.v = NULL;
    ncx->facts.n = ncx->facts.cap = 0;
}

void facts_push(NormCx *ncx, CId term, bool val, Pos at) {
    if (!ncx || !term)
        return;
    if (ncx->facts.n == ncx->facts.cap) {
        size_t ncap = base_cap_grow(ncx->facts.cap, ncx->facts.n + 1, sizeof *ncx->facts.v, "norm facts");
        ncx->facts.v = (Fact *)base_realloc_n(ncx->facts.v, ncap, sizeof *ncx->facts.v, "norm facts");
        ncx->facts.cap = (uint32_t)ncap;
    }
    ncx->facts.v[ncx->facts.n].term = term;
    ncx->facts.v[ncx->facts.n].val = val;
    ncx->facts.v[ncx->facts.n].formed = at;
    ncx->facts.n++;
}

void facts_pop(NormCx *ncx, uint32_t saved_n) {
    if (ncx && saved_n <= ncx->facts.n)
        ncx->facts.n = saved_n;
}

bool facts_lookup(const NormCx *ncx, CId term, bool *out_val) {
    uint32_t i;

    if (!ncx || !term)
        return false;
    for (i = ncx->facts.n; i > 0; i--) {
        if (ncx->facts.v[i - 1].term == term) {
            if (out_val)
                *out_val = ncx->facts.v[i - 1].val;
            return true;
        }
    }
    return false;
}

static const CFn *find_fn(const NormCx *ncx, Sym name) {
    size_t i;

    for (i = 0; i < ncx->nfns; i++)
        if (ncx->fns[i] && ncx->fns[i]->name == name)
            return ncx->fns[i];
    return proof_cx_find_fn(ncx->pcx, name);
}

/* Try to symbolically execute a function body to a single return value.
 * Returns 0 if stuck (e.g., neutral branch condition) or trapped. */
static CId unfold_stmt(NormCx *ncx, CId s, bool *did_ret) {
    Core *c = ncx->pcx->core;
    const CNode *nd = core_get(c, s);
    uint32_t i;

    if (!nd || ncx->trapped)
        return 0;
    switch (nd->k) {
    case CK_RETURN:
        *did_ret = true;
        return (nd->n && nd->kid[0]) ? norm_term(ncx, nd->kid[0]) : 0;
    case CK_BLOCK:
        for (i = 0; i < nd->n; i++) {
            CId r = unfold_stmt(ncx, nd->kid[i], did_ret);
            if (*did_ret)
                return r;
            if (ncx->trapped)
                return 0;
        }
        return 0;
    case CK_IF: {
        CId cond = norm_term(ncx, nd->n > 0 ? nd->kid[0] : 0);
        const CNode *cn = core_get(c, cond);
        bool fv = false;
        if (cn && cn->k == CK_LIT_BOOL)
            return unfold_stmt(ncx, cn->lit ? (nd->n > 1 ? nd->kid[1] : 0) : (nd->n > 2 ? nd->kid[2] : 0), did_ret);
        if (facts_lookup(ncx, cond, &fv))
            return unfold_stmt(ncx, fv ? (nd->n > 1 ? nd->kid[1] : 0) : (nd->n > 2 ? nd->kid[2] : 0), did_ret);
        return 0; /* stuck on neutral condition */
    }
    default:
        *did_ret = true;
        return norm_term(ncx, s);
    }
}

CId norm_term(NormCx *ncx, CId t) {
    Core *c = ncx->pcx->core;
    const CNode *nd = core_get(c, t);
    bool fv = false;
    uint32_t i;

    if (!nd || ncx->trapped)
        return 0;
    if (!proof_fuel_step(ncx->pcx, 0, nd->at)) {
        ncx->trapped = true;
        return 0;
    }

    /* Check fact environment for exact term match. */
    if (facts_lookup(ncx, t, &fv))
        return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE, fv ? 1 : 0, 0, NULL, 0, nd->at);

    switch (nd->k) {
    case CK_LIT_INT:
    case CK_LIT_BOOL:
    case CK_LIT_CHAR:
    case CK_LIT_STR:
    case CK_VAR:
    case CK_BVAR:
    case CK_TYPE:
        return t;

    case CK_PRIM: {
        if (nd->n == 1) {
            CId a = norm_term(ncx, nd->kid[0]);
            const CNode *an = core_get(c, a);
            if (ncx->trapped) return 0;
            if (an && an->k == CK_LIT_BOOL && nd->op == OP_NOT)
                return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE, an->lit ? 0 : 1, 0, NULL, 0, nd->at);
            if (an && an->k == CK_LIT_INT) {
                unsigned bits = 32; bool sgn = true; uint64_t out = 0;
                (void)core_ty_is_int(c, an->ty, &bits, &sgn);
                if (io_un(nd->op, bits, sgn, an->lit, &out) != IO_OK) { ncx->trapped = true; return 0; }
                return core_mk(c, CK_LIT_INT, an->ty, OP_NONE, out, 0, NULL, 0, nd->at);
            }
            return core_mk(c, CK_PRIM, nd->ty, nd->op, 0, 0, &a, 1, nd->at);
        }
        if (nd->n == 2) {
            CId a = norm_term(ncx, nd->kid[0]);
            CId b;
            const CNode *an, *bn;
            if (ncx->trapped) return 0;
            an = core_get(c, a);
            /* Short-circuit closed boolean left operands. */
            if (nd->op == OP_LAND && an && an->k == CK_LIT_BOOL)
                return an->lit ? norm_term(ncx, nd->kid[1]) : a;
            if (nd->op == OP_LOR && an && an->k == CK_LIT_BOOL)
                return an->lit ? a : norm_term(ncx, nd->kid[1]);
            b = norm_term(ncx, nd->kid[1]);
            if (ncx->trapped) return 0;
            bn = core_get(c, b);
            if (an && bn && an->k == CK_LIT_INT && bn->k == CK_LIT_INT) {
                unsigned bits = 32; bool sgn = true; uint64_t out = 0;
                (void)core_ty_is_int(c, an->ty, &bits, &sgn);
                if (io_bin(nd->op, bits, sgn, an->lit, bn->lit, &out) != IO_OK) {
                    ncx->trapped = true;
                    return 0;
                }
                if (nd->op >= OP_EQ && nd->op <= OP_GE)
                    return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE, out ? 1 : 0, 0, NULL, 0, nd->at);
                return core_mk(c, CK_LIT_INT, an->ty, OP_NONE, out, 0, NULL, 0, nd->at);
            }
            if (an && bn && an->k == CK_LIT_BOOL && bn->k == CK_LIT_BOOL &&
                (nd->op == OP_EQ || nd->op == OP_NE)) {
                bool eq = (an->lit != 0) == (bn->lit != 0);
                return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE,
                               (nd->op == OP_EQ ? eq : !eq) ? 1 : 0, 0, NULL, 0, nd->at);
            }
            /* Neutral term stays neutral (C.3: x + 0 is NOT reduced). */
            {
                CId kids[2] = { a, b };
                CId res = core_mk(c, CK_PRIM, nd->ty, nd->op, 0, 0, kids, 2, nd->at);
                if (facts_lookup(ncx, res, &fv))
                    return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE, fv ? 1 : 0, 0, NULL, 0, nd->at);
                return res;
            }
        }
        return t;
    }

    case CK_CAST: {
        CId a = norm_term(ncx, nd->n ? nd->kid[0] : 0);
        const CNode *an = core_get(c, a);
        unsigned fb = 32, tb = 32; bool fs = true, ts = true;
        if (ncx->trapped) return 0;
        if (an && an->k == CK_LIT_INT && core_ty_is_int(c, nd->ty, &tb, &ts)) {
            uint64_t out = 0;
            (void)core_ty_is_int(c, an->ty, &fb, &fs);
            io_cast(fb, fs, tb, ts, an->lit, &out);
            return core_mk(c, CK_LIT_INT, nd->ty, OP_NONE, out, 0, NULL, 0, nd->at);
        }
        return core_mk(c, CK_CAST, nd->ty, OP_NONE, 0, 0, &a, 1, nd->at);
    }

    case CK_IF: {
        CId cond = norm_term(ncx, nd->n > 0 ? nd->kid[0] : 0);
        const CNode *cn = core_get(c, cond);
        if (ncx->trapped) return 0;
        if (cn && cn->k == CK_LIT_BOOL)
            return norm_term(ncx, cn->lit ? nd->kid[1] : (nd->n > 2 ? nd->kid[2] : 0));
        if (facts_lookup(ncx, cond, &fv))
            return norm_term(ncx, fv ? nd->kid[1] : (nd->n > 2 ? nd->kid[2] : 0));
        {
            CId tk = norm_term(ncx, nd->n > 1 ? nd->kid[1] : 0);
            CId ek = (nd->n > 2 && nd->kid[2]) ? norm_term(ncx, nd->kid[2]) : 0;
            CId kids[3] = { cond, tk, ek };
            return core_mk(c, CK_IF, nd->ty, OP_NONE, 0, 0, kids, ek ? 3 : 2, nd->at);
        }
    }

    case CK_CALL: {
        uint32_t nt = (uint32_t)nd->lit;
        uint32_t na = nd->n > nt ? nd->n - nt : 0;
        CId *kids = nd->n ? (CId *)xmalloc(nd->n * sizeof *kids) : NULL;
        const CFn *callee;
        CId neutral;
        for (i = 0; i < nt && i < nd->n; i++)
            kids[i] = nd->kid[i];
        for (i = 0; i < na; i++) {
            kids[nt + i] = norm_term(ncx, nd->kid[nt + i]);
            if (ncx->trapped) { free(kids); return 0; }
        }
        neutral = core_mk(c, CK_CALL, nd->ty, OP_NONE, nt, nd->name, kids, nd->n, nd->at);
        callee = find_fn(ncx, nd->name);
        if (callee && callee->body && callee->np == na && ncx->depth < 128) {
            CId body = callee->body;
            bool did_ret = false;
            CId res;
            for (i = 0; i < na; i++)
                body = core_subst(c, body, callee->params[i], kids[nt + i]);
            ncx->depth++;
            res = unfold_stmt(ncx, body, &did_ret);
            ncx->depth--;
            free(kids);
            if (ncx->trapped)
                return 0;
            return did_ret && res ? res : neutral;
        }
        free(kids);
        return neutral;
    }

    case CK_APP: {
        CId fn = norm_term(ncx, nd->n > 0 ? nd->kid[0] : 0);
        CId arg = norm_term(ncx, nd->n > 1 ? nd->kid[1] : 0);
        const CNode *fnn = core_get(c, fn);
        if (ncx->trapped) return 0;
        if (fnn && fnn->k == CK_LAM && fnn->n >= 2)
            return norm_term(ncx, core_subst_bvar(c, fnn->kid[1], 0, arg));
        {
            CId kids[2] = { fn, arg };
            return core_mk(c, CK_APP, nd->ty, OP_NONE, 0, 0, kids, 2, nd->at);
        }
    }

    case CK_TUPLE:
    case CK_STRUCT:
    case CK_ARRAY:
    case CK_VARIANT: {
        CId *kids = nd->n ? (CId *)xmalloc(nd->n * sizeof *kids) : NULL;
        CId res;
        for (i = 0; i < nd->n; i++) {
            kids[i] = norm_term(ncx, nd->kid[i]);
            if (ncx->trapped) { free(kids); return 0; }
        }
        res = core_mk(c, nd->k, nd->ty, OP_NONE, nd->lit, nd->name, kids, nd->n, nd->at);
        free(kids);
        return res;
    }

    case CK_FIELD: {
        CId base = norm_term(ncx, nd->n ? nd->kid[0] : 0);
        const CNode *bn = core_get(c, base);
        if (ncx->trapped) return 0;
        if (bn && (bn->k == CK_TUPLE || bn->k == CK_STRUCT) && nd->lit < bn->n)
            return bn->kid[nd->lit];
        return core_mk(c, CK_FIELD, nd->ty, OP_NONE, nd->lit, nd->name, &base, 1, nd->at);
    }

    default:
        return t;
    }
}

CId norm_prop(NormCx *ncx, CId p) {
    Core *c = ncx->pcx->core;
    const CNode *nd = core_get(c, p);

    if (!nd || ncx->trapped)
        return 0;
    switch (nd->k) {
    case CK_EQ: {
        CId lhs = norm_term(ncx, nd->n > 1 ? nd->kid[1] : 0);
        CId rhs = norm_term(ncx, nd->n > 2 ? nd->kid[2] : 0);
        CId kids[3] = { nd->n > 0 ? nd->kid[0] : 0, lhs, rhs };
        return ncx->trapped ? 0 : core_mk(c, CK_EQ, nd->ty, OP_NONE, 0, 0, kids, 3, nd->at);
    }
    case CK_HOLDS: {
        CId b = norm_term(ncx, nd->n ? nd->kid[0] : 0);
        return ncx->trapped ? 0 : core_mk(c, CK_HOLDS, nd->ty, OP_NONE, 0, 0, &b, 1, nd->at);
    }
    case CK_IMPL: {
        CId l = norm_prop(ncx, nd->n > 0 ? nd->kid[0] : 0);
        CId r = norm_prop(ncx, nd->n > 1 ? nd->kid[1] : 0);
        CId kids[2] = { l, r };
        return ncx->trapped ? 0 : core_mk(c, CK_IMPL, nd->ty, OP_NONE, 0, 0, kids, 2, nd->at);
    }
    case CK_FORALL:
    case CK_EXISTS: {
        CId body = norm_prop(ncx, nd->n > 1 ? nd->kid[1] : 0);
        CId kids[2] = { nd->n > 0 ? nd->kid[0] : 0, body };
        return ncx->trapped ? 0 : core_mk(c, nd->k, nd->ty, OP_NONE, 0, nd->name, kids, 2, nd->at);
    }
    default:
        return p;
    }
}

bool norm_equal_terms(NormCx *ncx, CId a, CId b) {
    CId na, nb;

    ncx->trapped = false;
    na = norm_term(ncx, a);
    if (ncx->trapped || !na)
        return false;
    nb = norm_term(ncx, b);
    if (ncx->trapped || !nb)
        return false;
    return na == nb;
}
