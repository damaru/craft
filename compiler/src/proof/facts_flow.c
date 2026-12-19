#include "facts_flow.h"

#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "syntax/ast.h"

static void flist_free(CFactList *fl) {
    free(fl->v);
    fl->v = NULL;
    fl->n = 0;
    fl->cap = 0;
}

static void flist_add(CFactList *fl, CFact f) {
    uint32_t i;

    for (i = 0; i < fl->n; i++) {
        if (fl->v[i].term == f.term && fl->v[i].val == f.val)
            return;
    }
    if (fl->n == fl->cap) {
        size_t ncap = base_cap_grow(fl->cap, fl->n + 1, sizeof *fl->v, "cfact list");
        fl->v = (CFact *)base_realloc_n(fl->v, ncap, sizeof *fl->v, "cfact list");
        fl->cap = (uint32_t)ncap;
    }
    fl->v[fl->n++] = f;
}

static void flist_copy(CFactList *dst, const CFactList *src) {
    uint32_t i;

    dst->n = 0;
    for (i = 0; i < src->n; i++)
        flist_add(dst, src->v[i]);
}

static void flist_intersect(CFactList *dst, const CFactList *other) {
    uint32_t i, j, w = 0;

    for (i = 0; i < dst->n; i++) {
        bool found = false;
        for (j = 0; j < other->n; j++) {
            if (dst->v[i].term == other->v[j].term && dst->v[i].val == other->v[j].val) {
                found = true;
                break;
            }
        }
        if (found)
            dst->v[w++] = dst->v[i];
    }
    dst->n = w;
}

static bool fact_mentions_root(const CFact *f, SirLocal root) {
    uint32_t i;

    for (i = 0; i < f->nroots; i++)
        if (f->roots[i] == root)
            return true;
    return false;
}

static void flist_kill_root(CFactList *fl, SirLocal root) {
    uint32_t i, w = 0;

    for (i = 0; i < fl->n; i++) {
        if (!fact_mentions_root(&fl->v[i], root))
            fl->v[w++] = fl->v[i];
    }
    fl->n = w;
}

/* Collect all free VarId roots referenced inside a Core term (for invalidation). */
static void collect_term_roots(const Core *c, CId id, uint32_t *buf, uint32_t *n, uint32_t cap) {
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd)
        return;
    if (nd->k == CK_VAR && nd->lit > 0) {
        uint32_t r = (uint32_t)nd->lit;
        for (i = 0; i < *n; i++)
            if (buf[i] == r)
                return;
        if (*n < cap)
            buf[(*n)++] = r;
        return;
    }
    for (i = 0; i < nd->n; i++)
        collect_term_roots(c, nd->kid[i], buf, n, cap);
}

static CFact make_cfact(ProofCx *pcx, CId term, bool val, SirPt pt, uint8_t origin) {
    CFact f;
    uint32_t tmp[32];
    uint32_t nr = 0;

    memset(&f, 0, sizeof f);
    f.term = term;
    f.val = val;
    f.formed_point = pt;
    f.origin = origin;
    collect_term_roots(pcx->core, term, tmp, &nr, 32);
    if (nr > 0) {
        f.roots = (uint32_t *)arena_alloc(pcx->ar, nr * sizeof(uint32_t));
        memcpy(f.roots, tmp, nr * sizeof(uint32_t));
        f.nroots = nr;
    }
    return f;
}

static COp map_sir_binop(uint8_t sub) {
    switch ((BinOp)sub) {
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

static CId local_var_cid(ProofCx *pcx, const SirBody *body, SirLocal loc, Pos at) {
    Sym nm = (loc < body->nlocals) ? body->locals[loc].name : 0;
    /* Encode SirLocal index directly as VarId (loc + 1 so 0 is unused). */
    return core_mk(pcx->core, CK_VAR, core_ty_int(pcx->core, 32, true),
                   OP_NONE, (VarId)(loc + 1u), nm, NULL, 0, at);
}

CId facts_sir_operand_to_core(ProofCx *pcx, const SirBody *body,
                              const SirOperand *op, const CId *local_exprs,
                              uint32_t nlocals, Pos at) {
    Core *c = pcx->core;

    if (!op)
        return 0;
    if (op->kind == SO_CONST && op->k) {
        switch (op->k->k) {
        case CV_BOOL:
            return core_mk(c, CK_LIT_BOOL, core_ty_prim(c, CTY_BOOL), OP_NONE,
                           op->k->as.b ? 1 : 0, 0, NULL, 0, at);
        case CV_INT: {
            uint64_t val = op->k->sgn ? (uint64_t)op->k->as.i : op->k->as.u;
            return core_mk(c, CK_LIT_INT, core_ty_int(c, 32, true), OP_NONE,
                           val, 0, NULL, 0, at);
        }
        case CV_CHAR:
            return core_mk(c, CK_LIT_CHAR, core_ty_prim(c, CTY_CHAR), OP_NONE,
                           op->k->as.ch, 0, NULL, 0, at);
        default:
            return 0;
        }
    }
    if (op->place.base == PB_LOCAL && op->place.nproj == 0) {
        SirLocal loc = op->place.id;
        if (loc < nlocals && local_exprs && local_exprs[loc] &&
            (body->locals[loc].flags & LF_TEMP))
            return local_exprs[loc];
        return local_var_cid(pcx, body, loc, at);
    }
    return 0;
}

static CId rvalue_to_core(ProofCx *pcx, const SirBody *body,
                          const SirRvalue *rv, const CId *local_exprs,
                          uint32_t nlocals, Pos at) {
    Core *c = pcx->core;

    if (!rv)
        return 0;
    switch ((RvKind)rv->kind) {
    case RV_USE:
        if (rv->n >= 1)
            return facts_sir_operand_to_core(pcx, body, &rv->ops[0], local_exprs, nlocals, at);
        return 0;
    case RV_UNARY:
        if (rv->n >= 1) {
            CId a = facts_sir_operand_to_core(pcx, body, &rv->ops[0], local_exprs, nlocals, at);
            COp op = (rv->sub == UN_NEG) ? OP_NEG : (rv->sub == UN_NOT) ? OP_NOT : OP_BNOT;
            if (!a) return 0;
            return core_mk(c, CK_PRIM, core_get(c, a)->ty, op, 0, 0, &a, 1, at);
        }
        return 0;
    case RV_BINARY:
        if (rv->n >= 2) {
            CId kids[2];
            COp op = map_sir_binop(rv->sub);
            CId ty;
            kids[0] = facts_sir_operand_to_core(pcx, body, &rv->ops[0], local_exprs, nlocals, at);
            kids[1] = facts_sir_operand_to_core(pcx, body, &rv->ops[1], local_exprs, nlocals, at);
            if (!kids[0] || !kids[1] || op == OP_NONE)
                return 0;
            ty = (op >= OP_EQ && op <= OP_GE) || op == OP_LAND || op == OP_LOR
               ? core_ty_prim(c, CTY_BOOL)
               : core_get(c, kids[0])->ty;
            return core_mk(c, CK_PRIM, ty, op, 0, 0, kids, 2, at);
        }
        return 0;
    case RV_LEN:
        if (rv->place.base == PB_LOCAL && rv->place.nproj == 0) {
            CId base = local_var_cid(pcx, body, rv->place.id, at);
            return core_mk(c, CK_LEN, core_ty_int(c, pcx->tgt.usize_bits, false),
                           OP_NONE, 0, 0, &base, 1, at);
        }
        return 0;
    default:
        return 0;
    }
}

void facts_flow_run(ProofCx *pcx, const SirBody *body, const BodyFacts *bf,
                    FactsCallCb on_call, void *ud) {
    uint32_t nb, i, j;
    SirBlock *rpo;
    uint32_t nrpo = 0;
    CFactList *in_facts;
    bool *visited;
    CId *local_exprs;
    const FnReq *self_req;

    if (!pcx || !body || body->nblocks == 0)
        return;

    nb = body->nblocks;
    rpo = (SirBlock *)xcalloc(nb, sizeof *rpo);
    sir_rpo(body, rpo, &nrpo);

    in_facts = (CFactList *)xcalloc(nb, sizeof *in_facts);
    visited = (bool *)xcalloc(nb, sizeof *visited);
    local_exprs = (CId *)xcalloc(body->nlocals ? body->nlocals : 1u, sizeof *local_exprs);

    /* Seed entry block with caller's own requires(...) clauses. */
    self_req = proof_cx_find_fn_req(pcx, body->name);
    if (self_req && body->entry < nb) {
        for (i = 0; i < self_req->nreqs; i++) {
            CId req = self_req->reqs[i];
            for (j = 0; j < self_req->np && j < body->nargs; j++) {
                /* Param j corresponds to SirLocal (1 + j). */
                CId lv = local_var_cid(pcx, body, 1u + j, body->pos);
                req = core_subst(pcx->core, req, self_req->params[j], lv);
            }
            if (req)
                flist_add(&in_facts[body->entry], make_cfact(pcx, req, true, 0, 0));
        }
        visited[body->entry] = true;
    } else if (body->entry < nb) {
        visited[body->entry] = true;
    }

    for (i = 0; i < nrpo; i++) {
        SirBlock b = rpo[i];
        const SirBlockData *blk = &body->blocks[b];
        CFactList cur = { NULL, 0, 0 };

        flist_copy(&cur, &in_facts[b]);

        /* C.3a loop-entry invalidation: kill any root mutated in the loop. */
        if ((blk->flags & BF_LOOP_HEADER) && bf && body->nlocals > 0) {
            Bits *inv = bits_new(pcx->ar, body->nlocals);
            facts_loop_invalidated(bf, b, inv);
            /* Note: roots in CFact are (SirLocal + 1). */
            for (j = 0; j < body->nlocals; j++) {
                if (bits_test(inv, j))
                    flist_kill_root(&cur, j + 1u);
            }
        }

        /* Replay statements in the block. */
        for (j = 0; j < blk->nstmt; j++) {
            const SirStmt *st = &blk->stmt[j];
            SirPt pt = blk->first + j;

            if (bf) {
                uint32_t nev = 0, k;
                const FactEvent *evs = facts_at(bf, pt, &nev);
                for (k = 0; k < nev; k++) {
                    if (evs[k].kind == FEV_ASSIGN || evs[k].kind == FEV_MUT_LOAN ||
                        evs[k].kind == FEV_RAW_EXPOSE) {
                        flist_kill_root(&cur, evs[k].root + 1u);
                        if (evs[k].root < body->nlocals)
                            local_exprs[evs[k].root] = 0;
                    } else if (evs[k].kind == FEV_UNSAFE_ENTER) {
                        cur.n = 0;
                    }
                }
            }

            if (st->kind == ST_ASSIGN && st->u.assign.dst.base == PB_LOCAL) {
                SirLocal dst = st->u.assign.dst.id;
                flist_kill_root(&cur, dst + 1u);
                if (dst < body->nlocals) {
                    if (st->u.assign.dst.nproj == 0)
                        local_exprs[dst] = rvalue_to_core(pcx, body, &st->u.assign.rv,
                                                          local_exprs, body->nlocals, st->org.pos);
                    else
                        local_exprs[dst] = 0;
                }
            }
        }

        /* Terminator handling: propagate branch facts or check calls. */
        {
            const SirTerm *tm = &blk->term;
            SirPt tpt = blk->first + blk->nstmt;

            if (tm->kind == TM_CALL) {
                if (on_call)
                    on_call(pcx, body, bf, tm, &cur, local_exprs, body->nlocals, ud);
                if (tm->u.call.dest.base == PB_LOCAL) {
                    flist_kill_root(&cur, tm->u.call.dest.id + 1u);
                    if (tm->u.call.dest.id < body->nlocals)
                        local_exprs[tm->u.call.dest.id] = 0;
                }
                if (tm->u.call.target != SIR_NONE && tm->u.call.target < nb) {
                    SirBlock succ = tm->u.call.target;
                    if (!visited[succ]) {
                        flist_copy(&in_facts[succ], &cur);
                        visited[succ] = true;
                    } else {
                        flist_intersect(&in_facts[succ], &cur);
                    }
                }
            } else if (tm->kind == TM_GOTO) {
                if (tm->u.go != SIR_NONE && tm->u.go < nb) {
                    SirBlock succ = tm->u.go;
                    if (!visited[succ]) {
                        flist_copy(&in_facts[succ], &cur);
                        visited[succ] = true;
                    } else {
                        flist_intersect(&in_facts[succ], &cur);
                    }
                }
            } else if (tm->kind == TM_SWITCH) {
                CId cond = facts_sir_operand_to_core(pcx, body, &tm->u.sw.discr,
                                                     local_exprs, body->nlocals, tm->org.pos);
                uint32_t k;
                for (k = 0; k < tm->u.sw.ncase; k++) {
                    SirBlock succ = tm->u.sw.cases[k].target;
                    CFactList branch = { NULL, 0, 0 };
                    if (succ == SIR_NONE || succ >= nb)
                        continue;
                    flist_copy(&branch, &cur);
                    if (cond && (tm->u.sw.cases[k].value == 0 || tm->u.sw.cases[k].value == 1))
                        flist_add(&branch, make_cfact(pcx, cond, tm->u.sw.cases[k].value != 0, tpt, 1));
                    if (!visited[succ]) {
                        flist_copy(&in_facts[succ], &branch);
                        visited[succ] = true;
                    } else {
                        flist_intersect(&in_facts[succ], &branch);
                    }
                    flist_free(&branch);
                }
                if (tm->u.sw.otherwise != SIR_NONE && tm->u.sw.otherwise < nb) {
                    SirBlock succ = tm->u.sw.otherwise;
                    CFactList branch = { NULL, 0, 0 };
                    flist_copy(&branch, &cur);
                    /* For boolean if/while switches (case 0 -> else, otherwise -> then,
                     * or case 1 -> then, otherwise -> else): infer the opposite fact. */
                    if (cond && tm->u.sw.ncase == 1) {
                        bool oth_val = (tm->u.sw.cases[0].value == 0);
                        flist_add(&branch, make_cfact(pcx, cond, oth_val, tpt, 1));
                    }
                    if (!visited[succ]) {
                        flist_copy(&in_facts[succ], &branch);
                        visited[succ] = true;
                    } else {
                        flist_intersect(&in_facts[succ], &branch);
                    }
                    flist_free(&branch);
                }
            }
        }

        flist_free(&cur);
    }

    for (i = 0; i < nb; i++)
        flist_free(&in_facts[i]);
    free(in_facts);
    free(visited);
    free(local_exprs);
    free(rpo);
}
