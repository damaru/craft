/* borrowck e13: region inference driver and shared constraint helpers
 * (spec/borrow-checker.md §10.5-§10.6, §10.12; compiler/docs/sir.md
 * "Region inference").
 *
 * `regions_run` allocates the region variables, computes liveness, walks
 * every statement and terminator emitting outlives constraints through the
 * constraint passes (`cons_assign.c`, `cons_call.c`, `cons_ret.c`), solves
 * the constraints and computes the loan flow. It reports no diagnostics:
 * the universal-region/escape checks and the conflict pass are later
 * tasks. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "check/check.h"
#include "check/cons.h"
#include "check/intrin_rules.h"
#include "check/liveness.h"
#include "check/region.h"
#include "check/regvars.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "sir/tyview.h"

/* ---- constraint and variable helpers ---- */

void cons_add(RegionCx *rcx, RVar longer, RVar shorter, SirPt at,
              RegReason reason) {
    Outlives o;
    Arena *ar;

    if (!rcx || longer == SIR_NONE || shorter == SIR_NONE)
        return;
    if (longer >= rcx->nvars || shorter >= rcx->nvars)
        return;
    o.longer = longer;
    o.shorter = shorter;
    o.at = at;
    o.reason = (uint8_t)reason;
    ar = (rcx->body && rcx->body->arena) ? rcx->body->arena : NULL;
    if (!ar) {
        vec_push(&rcx->cons, o);
        return;
    }
    if (rcx->cons.n == rcx->cons.cap) {
        size_t ncap = rcx->cons.cap ? rcx->cons.cap * 2u : 16u;
        Outlives *nv;

        if (ncap > SIZE_MAX / sizeof *nv)
            base_alloc_too_large("region constraints");
        nv = (Outlives *)arena_alloc(ar, ncap * sizeof *nv);
        if (!nv)
            return;
        if (rcx->cons.n && rcx->cons.v)
            memcpy(nv, rcx->cons.v, rcx->cons.n * sizeof *nv);
        rcx->cons.v = nv;
        rcx->cons.cap = ncap;
    }
    rcx->cons.v[rcx->cons.n++] = o;
}

RVar cons_new_var(RegionCx *rcx) {
    if (!rcx)
        return SIR_NONE;
    return regions_new_vars(rcx, 1);
}

void cons_push_call(RegionCx *rcx, const CallInst *ci) {
    Arena *ar;
    CallInst *nv;

    if (!rcx || !ci)
        return;
    ar = (rcx->body && rcx->body->arena) ? rcx->body->arena : NULL;
    if (!ar) {
        vec_push(&rcx->calls, *ci);
        return;
    }
    if (rcx->calls.n == rcx->calls.cap) {
        size_t ncap = rcx->calls.cap ? rcx->calls.cap * 2u : 8u;

        if (ncap > SIZE_MAX / sizeof *nv)
            base_alloc_too_large("call instances");
        nv = (CallInst *)arena_alloc(ar, ncap * sizeof *nv);
        if (!nv)
            return;
        if (rcx->calls.n && rcx->calls.v)
            memcpy(nv, rcx->calls.v, rcx->calls.n * sizeof *nv);
        rcx->calls.v = nv;
        rcx->calls.cap = ncap;
    }
    rcx->calls.v[rcx->calls.n++] = *ci;
}

/* ---- canonical slots ---- */

SirSlot *cons_type_slots(const TyView *tv, SirTy ty, uint32_t *n_out) {
    uint32_t cap = 8, n;
    SirSlot *buf;

    if (n_out)
        *n_out = 0;
    if (!tv || !tv->slots || !ty)
        return NULL;
    buf = (SirSlot *)xmalloc((size_t)cap * sizeof *buf);
    for (;;) {
        n = tv->slots(tv->cx, ty, buf, cap);
        if (n < cap) {
            if (n == 0) {
                free(buf);
                return NULL;
            }
            if (n_out)
                *n_out = n;
            return buf;
        }
        {
            uint32_t next = n > cap ? n : cap * 2u;

            if (next <= cap || next > (1u << 30)) {
                free(buf);
                if (n_out)
                    *n_out = 0;
                return NULL;
            }
            cap = next;
            buf = (SirSlot *)base_realloc_n(buf, cap, sizeof *buf,
                                            "constraint slot buffer");
        }
    }
}

uint32_t cons_type_slot_count(const TyView *tv, SirTy ty) {
    uint32_t n = 0;
    SirSlot *buf = cons_type_slots(tv, ty, &n);

    free(buf);
    return n;
}

/* ---- place and operand slot mapping ---- */

static bool place_present(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->id == SIR_NONE)
        return false;
    if (p->base == PB_LOCAL)
        return p->id < b->nlocals;
    if (p->base == PB_GLOBAL)
        return p->id < b->nglobals;
    return false;
}

static uint32_t slots_of(const TyView *tv, SirTy ty) {
    return cons_type_slot_count(tv, ty);
}

/* Compute the slot offset of PLACE's type inside its root local's canonical
 * slot sequence, and its type in *PTY. Returns false when the offset cannot
 * be derived through the TyView (the caller then uses fresh variables). */
static bool place_slot_offset(const TyView *tv, const SirBody *b,
                              const SirPlace *p, uint32_t *off_out,
                              SirTy *pty_out) {
    const SirLocalDecl *ld;
    SirTy cur;
    uint32_t off = 0, np, i;

    *off_out = 0;
    *pty_out = NULL;
    if (!place_present(b, p))
        return false;
    if (p->base != PB_LOCAL)
        return false;
    ld = &b->locals[p->id];
    cur = ld->ty;
    np = p->proj ? p->nproj : 0;
    for (i = 0; i < np; i++) {
        const SirProj *pr = &p->proj[i];
        SirTy base = pr->ty ? pr->ty : cur;
        SirTyKind k;

        if (!tv || !tv->kind || !base) {
            *pty_out = cur;
            return false;
        }
        k = tv->kind(tv->cx, base);
        cur = base;
        switch (pr->kind) {
        case PJ_FIELD:
            if (k == STK_STRUCT || k == STK_UNION) {
                uint32_t nf = tv->nfields ? tv->nfields(tv->cx, base) : 0;
                uint32_t j;

                if (pr->idx >= nf) {
                    *pty_out = cur;
                    return false;
                }
                for (j = 0; j < pr->idx; j++)
                    off += slots_of(tv, tv->field ? tv->field(tv->cx, base, j) : NULL);
                cur = tv->field ? tv->field(tv->cx, base, pr->idx) : NULL;
            } else if (k == STK_TUPLE) {
                uint32_t na = tv->nargs ? tv->nargs(tv->cx, base) : 0;
                uint32_t j;

                if (pr->idx >= na) {
                    *pty_out = cur;
                    return false;
                }
                for (j = 0; j < pr->idx; j++)
                    off += slots_of(tv, tv->arg ? tv->arg(tv->cx, base, j) : NULL);
                cur = tv->arg ? tv->arg(tv->cx, base, pr->idx) : NULL;
            } else {
                *pty_out = cur;
                return false;
            }
            break;
        case PJ_INDEX:
            if (k == STK_SLICE || k == STK_SLICE_MUT) {
                off += 1u;
                cur = tv->arg ? tv->arg(tv->cx, base, 0) : NULL;
            } else if (k == STK_ARRAY || k == STK_PTR || k == STK_OWN ||
                       k == STK_GC) {
                cur = tv->arg ? tv->arg(tv->cx, base, 0) : NULL;
            } else {
                *pty_out = cur;
                return false;
            }
            break;
        case PJ_DEREF:
            if (k == STK_REF || k == STK_MUT) {
                off += 1u;
                cur = tv->arg ? tv->arg(tv->cx, base, 0) : NULL;
            } else if (k == STK_OWN || k == STK_GC || k == STK_PTR) {
                cur = tv->arg ? tv->arg(tv->cx, base, 0) : NULL;
            } else if (k == STK_DYN_REF || k == STK_DYN_MUT ||
                       k == STK_DYN_OWN) {
                off += 1u;
                cur = tv->arg ? tv->arg(tv->cx, base, 0) : NULL;
            } else {
                *pty_out = cur;
                return false;
            }
            break;
        case PJ_DOWNCAST:
        default:
            *pty_out = cur;
            return false;
        }
    }
    *off_out = off;
    *pty_out = cur;
    return true;
}

static RVar slot_var_for_global(ConsCtx *cc, const SirSlot *sl) {
    if (!sl)
        return SIR_NONE;
    if (sl->kind == (uint8_t)SRK_STATIC)
        return 0;
    if (sl->kind == (uint8_t)SRK_PARAM && sl->id < cc->rcx->nuniv)
        return sl->id + 1u;
    return cons_new_var(cc->rcx);
}

SirTy cons_place_type(ConsCtx *cc, const SirPlace *place) {
    const TyView *tv;
    SirTy cur;
    uint32_t np, i;

    if (!cc || !cc->body || !cc->rcx || !place || !place_present(cc->body, place))
        return NULL;
    if (place->base == PB_GLOBAL)
        return cc->body->globals[place->id].ty;
    tv = cc->body->tv;
    cur = cc->body->locals[place->id].ty;
    np = place->proj ? place->nproj : 0;
    for (i = 0; i < np; i++) {
        const SirProj *pr = &place->proj[i];
        SirTy base = pr->ty ? pr->ty : cur;
        SirTyKind k;

        if (!tv || !tv->kind || !base || !tv->arg)
            return cur;
        k = tv->kind(tv->cx, base);
        switch (pr->kind) {
        case PJ_FIELD:
            if (k == STK_STRUCT || k == STK_UNION)
                cur = tv->field ? tv->field(tv->cx, base, pr->idx) : NULL;
            else if (k == STK_TUPLE)
                cur = tv->arg(tv->cx, base, pr->idx);
            else
                return cur;
            break;
        case PJ_INDEX:
            if (k == STK_SLICE || k == STK_SLICE_MUT || k == STK_ARRAY ||
                k == STK_PTR || k == STK_OWN || k == STK_GC)
                cur = tv->arg(tv->cx, base, 0);
            else
                return cur;
            break;
        case PJ_DEREF:
            if (k == STK_REF || k == STK_MUT || k == STK_OWN || k == STK_GC ||
                k == STK_PTR || k == STK_DYN_REF || k == STK_DYN_MUT ||
                k == STK_DYN_OWN)
                cur = tv->arg(tv->cx, base, 0);
            else
                return cur;
            break;
        case PJ_DOWNCAST:
        default:
            return cur;
        }
    }
    return cur;
}

uint32_t cons_place_slots(ConsCtx *cc, const SirPlace *place, ConsSlot **out) {
    const TyView *tv;
    SirSlot *slots;
    ConsSlot *res;
    SirTy pty = NULL;
    uint32_t n = 0, off = 0, j;
    bool have_off = false;

    if (out)
        *out = NULL;
    if (!cc || !cc->body || !cc->rcx || !place || !place_present(cc->body, place))
        return 0;
    tv = cc->body->tv;
    if (!tv)
        return 0;
    if (place->base == PB_LOCAL) {
        if (!have_off)
            have_off = place_slot_offset(tv, cc->body, place, &off, &pty);
        if (!pty)
            pty = cc->body->locals[place->id].ty;
    } else {
        pty = cc->body->globals[place->id].ty;
    }
    slots = cons_type_slots(tv, pty, &n);
    if (!slots || n == 0) {
        free(slots);
        return 0;
    }
    res = (ConsSlot *)xcalloc(n, sizeof *res);
    for (j = 0; j < n; j++) {
        RVar v = SIR_NONE;

        res[j].variance = slots[j].var;
        if (place->base == PB_GLOBAL) {
            v = slot_var_for_global(cc, &slots[j]);
        } else if (have_off && cc->rcx->local_var0 &&
                   cc->rcx->local_nslots &&
                   place->id < cc->body->nlocals &&
                   off + j < cc->rcx->local_nslots[place->id]) {
            v = regions_slot_var(cc->rcx, place->id, off + j);
        }
        if (v == SIR_NONE)
            v = cons_new_var(cc->rcx);
        res[j].var = v;
    }
    free(slots);
    if (out)
        *out = res;
    else
        free(res);
    return n;
}

uint32_t cons_operand_slots(ConsCtx *cc, const SirOperand *op, ConsSlot **out) {
    const TyView *tv;
    SirSlot *slots;
    ConsSlot *res;
    uint32_t n = 0, j;

    if (out)
        *out = NULL;
    if (!cc || !cc->body || !cc->rcx || !op)
        return 0;
    if ((op->kind == SO_COPY || op->kind == SO_MOVE) &&
        place_present(cc->body, &op->place))
        return cons_place_slots(cc, &op->place, out);
    tv = cc->body->tv;
    if (!tv || !op->ty)
        return 0;
    slots = cons_type_slots(tv, op->ty, &n);
    if (!slots || n == 0) {
        free(slots);
        return 0;
    }
    res = (ConsSlot *)xcalloc(n, sizeof *res);
    for (j = 0; j < n; j++) {
        RVar v;

        res[j].variance = slots[j].var;
        v = slot_var_for_global(cc, &slots[j]);
        res[j].var = v;
    }
    free(slots);
    if (out)
        *out = res;
    else
        free(res);
    return n;
}

/* ---- flow constraints ---- */

void cons_flow_var(ConsCtx *cc, RVar src, RVar dst, uint8_t variance,
                   SirPt at, RegReason reason) {
    if (!cc || !cc->rcx || src == SIR_NONE || dst == SIR_NONE)
        return;
    switch (variance) {
    case (uint8_t)SV_CO:
        cons_add(cc->rcx, src, dst, at, reason);
        break;
    case (uint8_t)SV_CONTRA:
        cons_add(cc->rcx, dst, src, at, reason);
        break;
    case (uint8_t)SV_INV:
        cons_add(cc->rcx, dst, src, at, reason);
        cons_add(cc->rcx, src, dst, at, reason);
        break;
    case (uint8_t)SV_BIV:
    default:
        break;
    }
}

void cons_flow_src_slots(ConsCtx *cc, const ConsSlot *src, uint32_t nsrc,
                         const RVar *dstvars, uint32_t ndst, SirPt at,
                         RegReason reason) {
    uint32_t j, n;

    if (!cc || !src || !dstvars)
        return;
    n = nsrc < ndst ? nsrc : ndst;
    for (j = 0; j < n; j++)
        cons_flow_var(cc, src[j].var, dstvars[j], src[j].variance, at, reason);
}

void cons_flow_dst_slots(ConsCtx *cc, const RVar *srcvars, uint32_t nsrc,
                         const ConsSlot *dst, uint32_t ndst, SirPt at,
                         RegReason reason) {
    uint32_t j, n;

    if (!cc || !srcvars || !dst)
        return;
    n = nsrc < ndst ? nsrc : ndst;
    for (j = 0; j < n; j++)
        cons_flow_var(cc, srcvars[j], dst[j].var, dst[j].variance, at, reason);
}

void cons_flow_between(ConsCtx *cc, const ConsSlot *src, uint32_t nsrc,
                       const ConsSlot *dst, uint32_t ndst,
                       bool variance_of_src, SirPt at, RegReason reason) {
    uint32_t j, n;

    if (!cc || !src || !dst)
        return;
    n = nsrc < ndst ? nsrc : ndst;
    for (j = 0; j < n; j++) {
        uint8_t var = variance_of_src ? src[j].variance : dst[j].variance;

        cons_flow_var(cc, src[j].var, dst[j].var, var, at, reason);
    }
}

/* ---- the driver ---- */

int regions_run(CheckCx *cx, SirBody *b, RegionCx *rcx, LoanFlow *lf) {
    ConsCtx cc;
    Live *live;
    uint32_t blk;

    if (!b || !rcx || !lf)
        return 1;
    memset(rcx, 0, sizeof *rcx);
    memset(lf, 0, sizeof *lf);
    rcx->body = b;

    regions_alloc(rcx, cx);
    if (!rcx->val || rcx->nvars == 0) {
        /* A body with no variables still gets an empty loan flow. */
        loanflow_compute(rcx, lf);
        return 0;
    }

    live = live_compute(b);
    if (live)
        regions_liveness(rcx, live);

    memset(&cc, 0, sizeof cc);
    cc.cx = cx;
    cc.body = b;
    cc.rcx = rcx;
    cc.live = live;

    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            SirPt at = bd->first + si;

            if (s->kind == ST_ASSIGN)
                cons_rvalue(&cc, &s->u.assign.rv, &s->u.assign.dst, at);
        }
        {
            SirPt at = bd->first + bd->nstmt;

            if (bd->term.kind == TM_CALL)
                cons_call_term(&cc, &bd->term, at);
            cons_ret_term(&cc, blk, &bd->term, at);
        }
    }
    cons_dyn_obligations(&cc);

    if (regions_solve(rcx) != 0)
        return 1;
    loanflow_compute(rcx, lf);
    return 0;
}
