/* borrowck e12: return, closure captures, scope/task regions and dyn payload
 * constraints (spec/borrow-checker.md §10.5-§10.6, §10.11, §10.12;
 * compiler/docs/sir.md "Region inference" item 4, "Intrinsics").
 *
 *   - `TM_RETURN`: the return slot `_0`'s region slots flow into the
 *     universal result regions described by the body signature's result
 *     slots (`SG_STATIC` -> static, `SG_LIFE i` -> universal i+1). A type
 *     parameter slot (`SG_TPARAM`) has no body-local region occurrence and
 *     is skipped, matching `TyView.slots`.
 *   - `RV_CLOSURE`: each borrow capture's loan region is constrained against
 *     the closure value's outer lifetime slot for `ref`/`mut` stack closures
 *     (`capture_region: closure_lifetime`); a borrow captured by an `own`/
 *     `gc` closure is forced to contain `static`, so the escape check can
 *     report E014.
 *   - `IN_SCOPE_ENTER`: the scope-region variable gets the points of the
 *     scope (blocks reachable after the enter call until a barrier block,
 *     inclusive).
 *   - `IN_TASK_START`: every borrow capture's loan region must contain the
 *     scope region of the token operand (`capture_loan: scope_region`).
 *   - `dyn_own(R + a)`: each `DynOutlives` obligation generics recorded for the
 *     function (`gen_dyn_obligations`) constrains every payload-lifetime
 *     slot of the matching `SCK_DYN` cast to outlive `a` (`payload: a`). */

#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "check/cons.h"
#include "check/intrin_rules.h"
#include "check/regvars.h"
#include "check/univ.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sir/bits.h"
#include "sir/intrin.h"
#include "sir/tyview.h"

/* ---- HIR declaration lookup for gen_dyn_obligations ---- */

static const HirDef *def_in_def(const HirDef *d, HirId decl);

static const HirDef *def_in_list(const HirDefs *ds, HirId decl) {
    uint32_t i;

    if (!ds || !ds->v)
        return NULL;
    for (i = 0; i < ds->n; i++) {
        const HirDef *hit = def_in_def(ds->v[i], decl);

        if (hit)
            return hit;
    }
    return NULL;
}

static const HirDef *def_in_scope(const HirScope *sc, HirId decl) {
    uint32_t i;

    if (!sc || !sc->v)
        return NULL;
    for (i = 0; i < sc->n; i++) {
        const HirDef *hit = def_in_def(sc->v[i], decl);

        if (hit)
            return hit;
    }
    return NULL;
}

static const HirDef *def_in_def(const HirDef *d, HirId decl) {
    const HirDef *hit = NULL;

    if (!d)
        return NULL;
    if (d->ast && (HirId)d->ast->id == decl)
        return d;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:
        hit = def_in_scope(d->as.agg.members, decl);
        break;
    case DK_ENUM:
        hit = def_in_scope(d->as.en.members, decl);
        break;
    case DK_REQ:
        hit = def_in_list(&d->as.req.ops, decl);
        break;
    case DK_SATISFY:
        hit = def_in_list(&d->as.sat.ops, decl);
        break;
    default:
        break;
    }
    return hit;
}

static const HirDef *find_body_def(const CheckCx *cx, const SirBody *b) {
    uint32_t i;

    if (!cx || !cx->sema || !b || b->decl == SIR_NONE || b->decl == 0)
        return NULL;
    if (cx->sema->units) {
        for (i = 0; i < cx->sema->nunits; i++) {
            const HirUnit *u = cx->sema->units[i];
            const HirDef *hit;

            if (!u)
                continue;
            hit = def_in_list(&u->items, b->decl);
            if (hit)
                return hit;
            hit = def_in_list(&u->hidden, b->decl);
            if (hit)
                return hit;
        }
    }
    return def_in_scope(cx->sema->prelude, b->decl);
}

/* ---- return against universal result regions ---- */

static void cons_return(ConsCtx *cc, SirPt at) {
    const SirBody *b = cc->body;
    const SirSig *sig = b->sig;
    ConsSlot *ds = NULL;
    uint32_t nd, j, ne = 0, nrs;
    RVar *exp = NULL;
    SirPlace retp;

    if (!sig || !sig->rslots.s || sig->rslots.n == 0)
        return;
    if (b->nlocals == 0)
        return;
    retp = sir_place_local((SirBody *)b, 0);
    nd = cons_place_slots(cc, &retp, &ds);
    if (nd == 0) {
        free(ds);
        return;
    }
    nrs = sig->rslots.n;
    exp = (RVar *)xcalloc(nrs, sizeof *exp);
    for (j = 0; j < nrs; j++) {
        const SigSlot *sl = &sig->rslots.s[j];

        if (sl->kind == SG_STATIC) {
            exp[ne++] = 0;
        } else if (sl->kind == SG_LIFE) {
            exp[ne++] = sl->idx < cc->rcx->nuniv ? sl->idx + 1u : 0u;
        }
        /* SG_TPARAM: an abstract type has no body-local slots. */
    }
    if (ne > nd)
        ne = nd;
    for (j = 0; j < ne; j++)
        cons_flow_var(cc, ds[j].var, exp[j], ds[j].variance, at, RS_RETURN);
    free(exp);
    free(ds);
}

/* ---- closure capture constraints ---- */

static bool type_is_borrow_kind(const TyView *tv, SirTy ty) {
    SirTyKind k;

    if (!tv || !tv->kind || !ty)
        return false;
    k = tv->kind(tv->cx, ty);
    switch (k) {
    case STK_REF: case STK_SLICE: case STK_STR: case STK_DYN_REF:
    case STK_CLOSURE_REF: case STK_MUT: case STK_SLICE_MUT:
    case STK_DYN_MUT: case STK_CLOSURE_MUT: case STK_HELD:
        return true;
    default:
        return false;
    }
}

void cons_closure_rvalue(ConsCtx *cc, const SirRvalue *rv,
                         const SirPlace *dst, SirPt at) {
    const SirBody *b;
    const TyView *tv;
    ConsSlot *ds = NULL;
    uint32_t nd, i;
    RVar outer = SIR_NONE;
    bool stack_closure = false;
    SirTyKind ck = STK_VOID;

    if (!cc || !cc->body || !cc->rcx || !rv)
        return;
    b = cc->body;
    tv = b->tv;
    nd = cons_place_slots(cc, dst, &ds);
    if (tv && tv->kind && rv->ty) {
        ck = tv->kind(tv->cx, rv->ty);
        if (ck == STK_CLOSURE_REF || ck == STK_CLOSURE_MUT) {
            stack_closure = true;
            if (nd > 0 && ds)
                outer = ds[0].var;
        }
    }
    for (i = 0; i < rv->n; i++) {
        const SirOperand *op = &rv->ops[i];
        SirTy oty = ir_operand_type(b, op);
        ConsSlot *os = NULL;
        uint32_t ns;

        if (!oty)
            oty = op->ty;
        if (!type_is_borrow_kind(tv, oty))
            continue;
        ns = cons_operand_slots(cc, op, &os);
        if (ns > 0 && os && os[0].var != SIR_NONE) {
            if (stack_closure && outer != SIR_NONE) {
                /* capture region contains the closure's outer lifetime */
                cons_add(cc->rcx, os[0].var, outer, at, RS_CAPTURE);
            } else if (!stack_closure) {
                /* borrow captured by an own/gc closure: must outlive static
                 * (rejected as E014 by the escape pass) */
                cons_add(cc->rcx, os[0].var, 0, at, RS_CAPTURE);
            }
        }
        free(os);
    }
    free(ds);
}

/* ---- scope region points ---- */

static uint32_t succ_capacity(const SirBody *b) {
    uint32_t i, m = 1;

    for (i = 0; i < b->nblocks; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t->kind == TM_SWITCH) {
            uint32_t n = t->u.sw.ncase + 1u;

            if (t->u.sw.otherwise != SIR_NONE)
                n++;
            if (n > m)
                m = n;
        }
    }
    return m;
}

static void cons_scope_enter(ConsCtx *cc, SirBlock blk, const SirTerm *t) {
    const SirBody *b = cc->body;
    RVar sv = ir_scope_var_for_block(cc->rcx, blk);
    SirBlock target;
    uint8_t *vis;
    uint32_t *queue;
    SirBlock *succ;
    uint32_t cap, head = 0, tail = 0;

    if (sv == SIR_NONE || sv >= cc->rcx->nvars)
        return;
    if (!t || t->kind != TM_CALL)
        return;
    target = t->u.call.target;
    if (target == SIR_NONE || target >= b->nblocks)
        return;
    vis = (uint8_t *)base_calloc_n(b->nblocks ? b->nblocks : 1u, 1,
                                   "scope region visited");
    queue = (uint32_t *)base_calloc_n(b->nblocks ? b->nblocks : 1u,
                                      sizeof *queue, "scope region queue");
    cap = succ_capacity(b);
    succ = (SirBlock *)base_calloc_n(cap, sizeof *succ, "scope region succs");
    vis[target] = 1;
    queue[tail++] = target;
    while (head < tail) {
        SirBlock cur = queue[head++];
        const SirBlockData *bd = &b->blocks[cur];
        uint32_t pt, ns, j;

        for (pt = bd->first; pt <= bd->first + bd->nstmt; pt++)
            bits_set(&cc->rcx->val[sv], pt);
        if (ir_is_barrier(&bd->term))
            continue;
        ns = sir_succs(b, cur, succ);
        for (j = 0; j < ns && j < cap; j++) {
            SirBlock to = succ[j];

            if (to == SIR_NONE || to >= b->nblocks || vis[to])
                continue;
            vis[to] = 1;
            queue[tail++] = to;
        }
    }
    free(succ);
    free(queue);
    free(vis);
}

/* ---- IN_TASK_START capture constraints ---- */

static void cons_task_start(ConsCtx *cc, SirBlock blk, const SirTerm *t,
                            SirPt at) {
    IrTaskStart ts;
    RVar sv;
    uint32_t i;

    if (!ir_task_start_from_term(cc->body, blk, t, &ts))
        return;
    if (!ts.token)
        return;
    sv = ir_scope_var_for_token(cc->rcx, cc->body, ts.token);
    if (sv == SIR_NONE || sv >= cc->rcx->nvars)
        return;
    for (i = 0; i < ts.ncapture; i++) {
        const SirOperand *cap = &ts.capture[i];
        ConsSlot *cs = NULL;
        uint32_t ncs;

        if (!ir_capture_is_borrow(cc->body, cap))
            continue;
        ncs = cons_operand_slots(cc, cap, &cs);
        if (ncs > 0 && cs && cs[0].var != SIR_NONE) {
            /* capture loan region contains the scope region */
            cons_add(cc->rcx, cs[0].var, sv, at, RS_CAPTURE);
        }
        free(cs);
    }
}

void cons_ret_term(ConsCtx *cc, SirBlock blk, const SirTerm *t, SirPt at) {
    if (!cc || !cc->body || !cc->rcx || !t)
        return;
    if (t->kind == TM_RETURN) {
        cons_return(cc, at);
        return;
    }
    if (t->kind != TM_CALL)
        return;
    if (ir_is_scope_enter(t))
        cons_scope_enter(cc, blk, t);
    if (ir_is_task_start(t))
        cons_task_start(cc, blk, t, at);
}

/* ---- dyn_own(R + a) payload obligations from generics ---- */

static RVar region_to_var(const RegionCx *rcx, const Region *r) {
    if (!r)
        return SIR_NONE;
    switch (r->k) {
    case RG_STATIC:
        return 0;
    case RG_NAMED: {
        RVar v = r->name ? univ_name_var(rcx, r->name) : SIR_NONE;

        if (v == SIR_NONE && r->idx < rcx->nuniv)
            v = r->idx + 1u;
        return v;
    }
    default:
        return SIR_NONE;
    }
}

void cons_dyn_obligations(ConsCtx *cc) {
    const HirDef *fn;
    const DynOutlives *obs = NULL;
    uint32_t nobs, k;

    if (!cc || !cc->cx || !cc->cx->gen || !cc->body)
        return;
    fn = find_body_def(cc->cx, cc->body);
    if (!fn)
        return;
    nobs = gen_dyn_obligations(cc->cx->gen, fn, &obs);
    if (nobs == 0 || !obs)
        return;
    for (k = 0; k < nobs; k++) {
        const DynOutlives *ob = &obs[k];
        RVar bv = region_to_var(cc->rcx, ob->bound);
        uint32_t blk, si;
        bool found = false;

        if (bv == SIR_NONE)
            continue;
        for (blk = 0; blk < cc->body->nblocks && !found; blk++) {
            const SirBlockData *bd = &cc->body->blocks[blk];

            for (si = 0; si < bd->nstmt; si++) {
                const SirStmt *s = &bd->stmt[si];
                const SirRvalue *rv;
                uint32_t nsl, j;
                ConsSlot *sl = NULL;

                if (s->kind != ST_ASSIGN)
                    continue;
                rv = &s->u.assign.rv;
                if (rv->kind != RV_CAST || rv->sub != (uint8_t)SCK_DYN)
                    continue;
                if (!(s->org.hexpr == ob->expr ||
                      (s->org.pos.file == ob->at.file &&
                       s->org.pos.off == ob->at.off)))
                    continue;
                if (!rv->ops || rv->n == 0)
                    continue;
                nsl = cons_operand_slots(cc, &rv->ops[0], &sl);
                for (j = 0; j < nsl; j++)
                    if (sl && sl[j].var != SIR_NONE)
                        cons_add(cc->rcx, sl[j].var, bv, bd->first + si,
                                 RS_ASSIGN);
                free(sl);
                found = true;
                break;
            }
        }
    }
}
