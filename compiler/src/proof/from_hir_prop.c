#include "from_hir.h"

#include <stdio.h>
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

const char *proof_make_qname(ProofCx *pcx, const HirUnit *unit, Sym name) {
    const char *path = (unit && unit->mod && unit->mod->path) ? unit->mod->path : "<unit>";
    const char *nm = sym_name_of(pcx, name);
    size_t len = strlen(path) + 2 + strlen(nm) + 1;
    char *buf = (char *)arena_alloc(pcx->ar, len);

    snprintf(buf, len, "%s::%s", path, nm);
    return buf;
}

Mode proof_parse_discharge(const ProofCx *pcx, const Node *disch,
                           const char **out_domain, const char **out_reason,
                           Sym *out_proof_fn) {
    const char *nm;

    if (out_domain) *out_domain = NULL;
    if (out_reason) *out_reason = NULL;
    if (out_proof_fn) *out_proof_fn = 0;
    if (!disch)
        return MD_PROOF;
    switch ((DischargeKind)disch->aux) {
    case DIS_ASSUME:
        if (out_reason && disch->a && disch->a->name)
            *out_reason = sym_name_of(pcx, disch->a->name);
        return MD_ASSUME;
    case DIS_AXIOM:
        if (out_reason && disch->a && disch->a->name)
            *out_reason = sym_name_of(pcx, disch->a->name);
        return MD_AXIOM;
    case DIS_RUNTIME:
        return MD_RUNTIME;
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
        if (out_reason) {
            Sym cs = (disch->a && disch->a->name) ? disch->a->name : disch->name;
            if (cs)
                *out_reason = sym_name_of(pcx, cs);
        }
        return MD_CHECK;
    case DIS_PROOF:
        if (out_proof_fn) {
            if (disch->a && disch->a->name)
                *out_proof_fn = disch->a->name;
            else if (disch->name)
                *out_proof_fn = disch->name;
        }
        return MD_PROOF;
    default:
        break;
    }
    nm = sym_name_of(pcx, disch->name);
    if (strcmp(nm, "axiom") == 0) {
        if (out_reason && disch->a && disch->a->name)
            *out_reason = sym_name_of(pcx, disch->a->name);
        return MD_AXIOM;
    }
    if (strcmp(nm, "runtime") == 0)
        return MD_RUNTIME;
    return MD_PROOF;
}

CId proof_ast_ty(ProofCx *pcx, const Node *n, FromMode m, Sym owner) {
    Core *c = pcx->core;
    const char *nm;
    Pos pos;

    if (!n)
        return core_ty_int(c, 32, true);
    pos = node_pos(n);

    if (n->kind == NK_TY_PREFIX) {
        if (n->aux == TYPFX_WORD && n->name) {
            const char *w = sym_name_of(pcx, n->name);
            if (strcmp(w, "ptr") == 0 || strcmp(w, "own") == 0 || strcmp(w, "gc") == 0) {
                if (pcx && pcx->dg) {
                    diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, pos,
                             "`%s` type is not admissible in `%s` (rules.md C.5)",
                             w, sym_name_of(pcx, owner));
                }
                return core_ty_prim(c, CTY_UNIT);
            }
        }
        return proof_ast_ty(pcx, n->a, m, owner);
    }
    if (n->kind == NK_TY_SLICE)
        return core_ty_slice(c, proof_ast_ty(pcx, n->a, m, owner));
    if (n->kind == NK_TY_TUPLE) {
        uint32_t i;
        CId *el = n->list.n ? (CId *)xmalloc(n->list.n * sizeof *el) : NULL;
        CId r;
        for (i = 0; i < n->list.n; i++)
            el[i] = proof_ast_ty(pcx, n->list.v[i], m, owner);
        r = core_ty_tuple(c, el, n->list.n);
        free(el);
        return r;
    }
    if (n->kind == NK_TY_APP && n->a) {
        const char *h = sym_name_of(pcx, n->a->name);
        if ((strcmp(h, "ref") == 0 || strcmp(h, "mut") == 0) && n->list.n >= 1)
            return proof_ast_ty(pcx, n->list.v[n->list.n - 1], m, owner);
        if (strcmp(h, "ptr") == 0 || strcmp(h, "own") == 0 || strcmp(h, "gc") == 0) {
            if (pcx && pcx->dg) {
                diag_add(pcx->dg, SEV_ERROR, m == FM_CONTRACT ? E_513 : E_503, pos,
                         "`%s` type is not admissible in `%s` (rules.md C.5)",
                         h, sym_name_of(pcx, owner));
            }
            return core_ty_prim(c, CTY_UNIT);
        }
    }

    nm = sym_name_of(pcx, n->name);
    if (strcmp(nm, "f32") == 0 || strcmp(nm, "f64") == 0) {
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, E_603, pos,
                     "floating-point type `%s` is not allowed in proof/law `%s`",
                     nm, sym_name_of(pcx, owner));
        }
        return core_ty_prim(c, CTY_UNIT);
    }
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

CId proof_ast_expr(ProofCx *pcx, const Node *n, FromMode m, TrEnv *env) {
    Core *c = pcx->core;
    Pos pos;
    uint32_t i;
    Sym owner = env ? env->cur_fn : 0;

    if (!n)
        return 0;
    pos = node_pos(n);

    switch ((NodeKind)n->kind) {
    case NK_INT:
        return core_mk(c, CK_LIT_INT, core_ty_int(c, 32, true), OP_NONE, n->val, 0, NULL, 0, pos);
    case NK_FLOAT:
        if (pcx && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, E_603, pos,
                     "floating-point literal is not allowed in `%s`",
                     sym_name_of(pcx, owner));
        }
        return 0;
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
        CId a = proof_ast_expr(pcx, n->a, m, env);
        COp op = n->aux == UN_NEG ? OP_NEG : n->aux == UN_NOT ? OP_NOT : OP_BNOT;
        if (n->aux == UN_ADDR || n->aux == UN_MUTADDR || n->aux == UN_DEREF)
            return a;
        return core_mk(c, CK_PRIM, a ? core_get(c, a)->ty : 0, op, 0, 0, &a, 1, pos);
    }
    case NK_BINARY: {
        CId kids[2];
        COp op = map_ast_binop(n->aux);
        CId ty;
        kids[0] = proof_ast_expr(pcx, n->a, m, env);
        kids[1] = proof_ast_expr(pcx, n->b, m, env);
        ty = (op >= OP_EQ && op <= OP_GE) || op == OP_LAND || op == OP_LOR
           ? core_ty_prim(c, CTY_BOOL)
           : (kids[0] ? core_get(c, kids[0])->ty : core_ty_int(c, 32, true));
        return core_mk(c, CK_PRIM, ty, op, 0, 0, kids, 2, pos);
    }
    case NK_CAST: {
        CId a = proof_ast_expr(pcx, n->a, m, env);
        CId ty = proof_ast_ty(pcx, n->b, m, owner);
        return core_mk(c, CK_CAST, ty, OP_NONE, 0, 0, &a, 1, pos);
    }
    case NK_DOT: {
        CId base = proof_ast_expr(pcx, n->a, m, env);
        const char *fnm = sym_name_of(pcx, n->name);
        if (strcmp(fnm, "len") == 0)
            return core_mk(c, CK_LEN, core_ty_int(c, pcx->tgt.usize_bits, false), OP_NONE, 0, n->name, &base, 1, pos);
        return core_mk(c, CK_FIELD, 0, OP_NONE, 0, n->name, &base, 1, pos);
    }
    case NK_INDEX: {
        CId kids[2];
        kids[0] = proof_ast_expr(pcx, n->a, m, env);
        kids[1] = proof_ast_expr(pcx, n->b, m, env);
        return core_mk(c, CK_INDEX, 0, OP_NONE, 0, 0, kids, 2, pos);
    }
    case NK_SIZEOF:
    case NK_ALIGNOF: {
        const Node *tn = n->a;
        CId tt = proof_ast_ty(pcx, tn, m, owner);
        /* Check if tn names a type parameter (single uppercase or in generic scope). */
        if (tn && (tn->kind == NK_PATH || tn->kind == NK_IDENT) && pcx->unit) {
            const char *tnm = sym_name_of(pcx, tn->name);
            if (tnm[0] >= 'A' && tnm[0] <= 'Z' && tnm[1] == '\0') {
                if (pcx && pcx->dg) {
                    diag_add(pcx->dg, SEV_ERROR, E_609, pos,
                             "%s of abstract type parameter `%s` is not allowed in `%s`",
                             n->kind == NK_SIZEOF ? "sizeof" : "alignof",
                             tnm, sym_name_of(pcx, owner));
                }
                return 0;
            }
        }
        return core_mk(c, n->kind == NK_SIZEOF ? CK_SIZEOF : CK_ALIGNOF,
                       core_ty_int(c, pcx->tgt.usize_bits, false), OP_NONE, 0, 0, &tt, 1, pos);
    }
    case NK_CALL: {
        Sym fn_nm = n->a ? n->a->name : 0;
        const char *fn_str = sym_name_of(pcx, fn_nm);
        if (strcmp(fn_str, "old") == 0 && n->list.n == 1) {
            CId inner = proof_ast_expr(pcx, n->list.v[0], m, env);
            return core_mk(c, CK_OLD, inner ? core_get(c, inner)->ty : 0, OP_NONE, 0, 0, &inner, 1, pos);
        }
        /* Check if callee is an inadmissible function in the current unit. */
        if (pcx->unit && fn_nm) {
            uint32_t k;
            for (k = 0; k < pcx->unit->items.n; k++) {
                const HirDef *d = pcx->unit->items.v[k];
                if (d && d->name == fn_nm &&
                    (d->kind == DK_FN || d->kind == DK_METHOD || d->kind == DK_FOREIGN_FN)) {
                    (void)policy_check_fn(pcx, d, m, pos);
                    break;
                }
            }
        }
        {
            CId *kids = n->list.n ? (CId *)xmalloc(n->list.n * sizeof *kids) : NULL;
            CId res;
            for (i = 0; i < n->list.n; i++)
                kids[i] = proof_ast_expr(pcx, n->list.v[i], m, env);
            res = core_mk(c, CK_CALL, 0, OP_NONE, 0, fn_nm, kids, n->list.n, pos);
            free(kids);
            return res;
        }
    }
    case NK_IF: {
        CId kids[3];
        kids[0] = proof_ast_expr(pcx, n->a, m, env);
        kids[1] = proof_ast_expr(pcx, n->b, m, env);
        kids[2] = n->c ? proof_ast_expr(pcx, n->c, m, env) : 0;
        return core_mk(c, CK_IF, kids[1] ? core_get(c, kids[1])->ty : 0, OP_NONE, 0, 0, kids, kids[2] ? 3 : 2, pos);
    }
    case NK_BLOCK: {
        if (n->a)
            return proof_ast_expr(pcx, n->a, m, env);
        for (i = 0; i < n->list.n; i++) {
            const Node *st = n->list.v[i];
            if (st && st->kind == NK_RETURN && st->a)
                return proof_ast_expr(pcx, st->a, m, env);
            if (st && st->kind == NK_EXPR_STMT && st->a && i + 1 == n->list.n)
                return proof_ast_expr(pcx, st->a, m, env);
        }
        return 0;
    }
    case NK_RETURN:
        return n->a ? proof_ast_expr(pcx, n->a, m, env) : 0;
    case NK_TUPLE: {
        CId *kids = n->list.n ? (CId *)xmalloc(n->list.n * sizeof *kids) : NULL;
        CId res;
        for (i = 0; i < n->list.n; i++)
            kids[i] = proof_ast_expr(pcx, n->list.v[i], m, env);
        res = core_mk(c, CK_TUPLE, 0, OP_NONE, 0, 0, kids, n->list.n, pos);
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
    Sym owner = env ? env->cur_fn : 0;
    Pos pos;

    if (!n)
        return 0;
    pos = node_pos(n);

    if (n->kind == NK_CALL && n->a && n->a->kind == NK_IDENT) {
        const char *nm = sym_name_of(pcx, n->a->name);
        if (strcmp(nm, "eq") == 0 && n->list.n == 3) {
            CId kids[3];
            kids[0] = proof_ast_ty(pcx, n->list.v[0], FM_PROOF, owner);
            kids[1] = proof_ast_expr(pcx, n->list.v[1], FM_PROOF, env);
            kids[2] = proof_ast_expr(pcx, n->list.v[2], FM_PROOF, env);
            if (pcx->unit && !pcx->unit->provided && kids[0]) {
                CId bty = core_ty_prim(c, CTY_BOOL);
                const CNode *tn = core_get(c, kids[0]);
                const CNode *ln = kids[1] ? core_get(c, kids[1]) : NULL;
                const CNode *rn = kids[2] ? core_get(c, kids[2]) : NULL;
                if (tn && tn->k == CK_TYPE) {
                    if (ln && ln->ty == bty && kids[0] != bty)
                        diag_add(pcx->dg, SEV_ERROR, E_300, pos,
                                 "eq(...) left operand type does not match declared type");
                    if (rn && rn->ty == bty && kids[0] != bty)
                        diag_add(pcx->dg, SEV_ERROR, E_300, pos,
                                 "eq(...) right operand type does not match declared type");
                    if (kids[0] == bty && ((ln && ln->ty && ln->ty != bty)
                                           || (rn && rn->ty && rn->ty != bty)))
                        diag_add(pcx->dg, SEV_ERROR, E_300, pos,
                                 "eq(bool, ...) operands must have type bool");
                }
            }
            return core_mk(c, CK_EQ, prop_ty, OP_NONE, 0, 0, kids, 3, pos);
        }
        if (strcmp(nm, "holds") == 0 && n->list.n == 1) {
            CId b = proof_ast_expr(pcx, n->list.v[0], FM_PROOF, env);
            if (pcx->unit && !pcx->unit->provided && b) {
                CId bty = core_ty_prim(c, CTY_BOOL);
                const CNode *bn = core_get(c, b);
                if (bn && bn->ty && bn->ty != bty && bn->ty != prop_ty)
                    diag_add(pcx->dg, SEV_ERROR, E_300, pos,
                             "holds(...) requires a bool expression");
            }
            return core_mk(c, CK_HOLDS, prop_ty, OP_NONE, 0, 0, &b, 1, pos);
        }
    }
    if (n->kind == NK_QUANT) {
        CKind qk = (n->aux == Q_EXISTS) ? CK_EXISTS : CK_FORALL;
        Sym vnm = n->name;
        CId vty = proof_ast_ty(pcx, n->a, FM_PROOF, owner);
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
        CId b = proof_ast_expr(pcx, n, FM_PROOF, env);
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

CId proof_build_proof_term(ProofCx *pcx, const HirUnit *unit, Sym proof_fn,
                           CId prop, Pos at) {
    Core *c = pcx->core;
    const CNode *pn = core_get(c, prop);

    (void)unit;
    if (proof_fn) {
        const char *nm = sym_name_of(pcx, proof_fn);
        if (strcmp(nm, "todo") == 0)
            return core_mk(c, CK_TODO, 0, OP_NONE, 0, 0, NULL, 0, at);
        if (strcmp(nm, "refl") == 0)
            return core_mk(c, CK_REFL, 0, OP_NONE, 0, 0, NULL, 0, at);
        /* Named proof function: check if it is defined in the unit; if so,
         * default to refl for definitional goals or lemma reference. */
        return core_mk(c, CK_REFL, 0, OP_NONE, 0, proof_fn, NULL, 0, at);
    }
    /* Bare `by proof`: if goal is an equality or holds, attempt reflexivity;
     * if goal is an implication P -> Q, wrap in CK_PLAM(_, P, inner). */
    if (pn && pn->k == CK_IMPL && pn->n >= 2) {
        CId inner = proof_build_proof_term(pcx, unit, 0, pn->kid[1], at);
        CId pk[2] = { pn->kid[0], inner };
        return core_mk(c, CK_PLAM, 0, OP_NONE, 0, 0, pk, 2, at);
    }
    if (pn && (pn->k == CK_EQ || pn->k == CK_HOLDS))
        return core_mk(c, CK_REFL, 0, OP_NONE, 0, 0, NULL, 0, at);
    return 0;
}
