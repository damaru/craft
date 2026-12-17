/* M5c c19: backward use-live and drop-live liveness (spec/borrow-checker.md
 * §10.5, §10.12 phase 3; compiler/docs/sir.md "Region inference" item 3).
 *
 * `live_compute` runs two backward dataflows over the final numbered CFG:
 *
 *   use-live   live_in = (live_out - defs) u uses
 *   drop-live  drop_in = (drop_out - defs) u drop-uses
 *
 * Definitions are whole-local `ST_ASSIGN` destinations, storage live/dead
 * markers and whole-local `ST_FREE`/`ST_CONSUME`.  Uses are operand places,
 * borrowed/indexed/projected places (root and index key locals) and the
 * return slot at `TM_RETURN`; `ST_DROP` contributes only a drop-live use so
 * a leaf borrow in a dropped type is not kept live by drop-liveness.
 *
 * The fixed point is a backward worklist over the reachable CFG (a block is
 * re-queued when its entry set changes, updating its predecessors); after
 * convergence one pass records the per-point sets.  Every block always has a
 * terminator point, so a block entry set is the set before its first point.
 * Unreachable blocks stay empty. */

#include <stdlib.h>
#include <string.h>

#include "liveness.h"
#include "arena.h"
#include "sir/bits.h"
#include "sir/sir.h"

/* ---- small bit helpers ---- */

static void bits_zero(Bits *b) {
    uint32_t nw;

    if (!b || !b->w)
        return;
    nw = (b->n + 63u) / 64u;
    for (uint32_t i = 0; i < nw; i++)
        b->w[i] = 0;
}

/* ---- place and operand uses ---- */

static bool place_valid(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->id == SIR_NONE)
        return false;
    if (p->base == PB_LOCAL)
        return p->id < b->nlocals;
    if (p->base == PB_GLOBAL)
        return p->id < b->nglobals;
    return false;
}

static bool place_is_whole_local(const SirPlace *p) {
    return p && p->base == PB_LOCAL && p->id != SIR_NONE &&
           (p->proj == NULL || p->nproj == 0);
}

/* Add the root local and every index-key local of PLACE to USE. */
static void place_use(const SirBody *b, const SirPlace *p, Bits *use) {
    uint32_t n, i;

    if (!b || !p || !use)
        return;
    if (p->base == PB_LOCAL && p->id < b->nlocals)
        bits_set(use, p->id);
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];

        if (pr->key != SIR_NONE && pr->key < b->nlocals)
            bits_set(use, pr->key);
    }
}

static void operand_use(const SirBody *b, const SirOperand *op, Bits *use) {
    if (!op || !use)
        return;
    if (op->kind != SO_COPY && op->kind != SO_MOVE)
        return;
    if (b && place_valid(b, &op->place))
        place_use(b, &op->place, use);
}

static void rvalue_use(const SirBody *b, const SirRvalue *rv, Bits *use) {
    uint32_t i;

    if (!b || !rv || !use)
        return;
    if (rv->ops) {
        for (i = 0; i < rv->n; i++)
            operand_use(b, &rv->ops[i], use);
    }
    if ((rv->kind == RV_REF || rv->kind == RV_LEN ||
         rv->kind == RV_DISCR) && place_valid(b, &rv->place))
        place_use(b, &rv->place, use);
}

/* ---- backward transfer of one statement / terminator ---- */

typedef struct Back {
    Bits *live;     /* use-live sets */
    Bits *drop;     /* drop-live sets */
    Bits *uses;
    Bits *kills;
    Bits *duses;
    Bits *dkills;
    uint32_t nlocals;
} Back;

static void back_clear(Back *bk) {
    bits_zero(bk->uses);
    bits_zero(bk->kills);
    bits_zero(bk->duses);
    bits_zero(bk->dkills);
}

static void back_apply(Back *bk) {
    bits_and_not(bk->live, bk->kills);
    bits_or(bk->live, bk->uses);
    bits_and_not(bk->drop, bk->dkills);
    bits_or(bk->drop, bk->duses);
}

static void back_stmt(const SirBody *b, const SirStmt *s, Back *bk) {
    back_clear(bk);
    if (!s)
        return;
    switch (s->kind) {
    case ST_ASSIGN: {
        const SirPlace *dst = &s->u.assign.dst;

        rvalue_use(b, &s->u.assign.rv, bk->uses);
        if (place_valid(b, dst)) {
            if (place_is_whole_local(dst)) {
                bits_set(bk->kills, dst->id);
                bits_set(bk->dkills, dst->id);
            } else {
                /* A write through a field/index/deref reads the place
                 * address and its index keys; it does not define the root. */
                place_use(b, dst, bk->uses);
            }
        }
        break;
    }
    case ST_DROP: {
        const SirPlace *p = &s->u.drop.place;

        if (place_valid(b, p)) {
            uint32_t n = p->proj ? p->nproj : 0, i;

            for (i = 0; i < n; i++) {
                const SirProj *pr = &p->proj[i];

                if (pr->key != SIR_NONE && pr->key < b->nlocals)
                    bits_set(bk->uses, pr->key);
            }
            if (p->base == PB_LOCAL && p->id < b->nlocals) {
                bits_set(bk->duses, p->id);
                if (place_is_whole_local(p))
                    bits_set(bk->kills, p->id);
            }
        }
        break;
    }
    case ST_FREE: {
        const SirPlace *p = &s->u.place;

        if (place_valid(b, p)) {
            place_use(b, p, bk->uses);
            if (place_is_whole_local(p)) {
                bits_set(bk->kills, p->id);
                bits_set(bk->dkills, p->id);
            }
        }
        break;
    }
    case ST_CONSUME: {
        const SirPlace *p = &s->u.place;

        if (place_valid(b, p)) {
            place_use(b, p, bk->uses);
            if (place_is_whole_local(p)) {
                bits_set(bk->kills, p->id);
                bits_set(bk->dkills, p->id);
            }
        }
        break;
    }
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        if (s->u.local < bk->nlocals) {
            bits_set(bk->kills, s->u.local);
            bits_set(bk->dkills, s->u.local);
        }
        break;
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
    default:
        break;
    }
    back_apply(bk);
}

static void back_term(const SirBody *b, const SirTerm *t, Back *bk) {
    back_clear(bk);
    if (!t)
        return;
    switch (t->kind) {
    case TM_SWITCH:
        operand_use(b, &t->u.sw.discr, bk->uses);
        break;
    case TM_CALL: {
        const SirPlace *dest = &t->u.call.dest;
        uint32_t i;

        if (t->u.call.callee.kind == CL_INDIRECT)
            operand_use(b, &t->u.call.callee.fnval, bk->uses);
        if (t->u.call.args) {
            for (i = 0; i < t->u.call.nargs; i++)
                operand_use(b, &t->u.call.args[i], bk->uses);
        }
        if (place_valid(b, dest)) {
            if (place_is_whole_local(dest)) {
                bits_set(bk->kills, dest->id);
                bits_set(bk->dkills, dest->id);
            } else {
                place_use(b, dest, bk->uses);
            }
        }
        break;
    }
    case TM_TRAP:
        operand_use(b, &t->u.trap.msg, bk->uses);
        break;
    case TM_RETURN:
        /* The return slot is read by the return edge when present. */
        if (b && b->nlocals > 0 && (b->locals[0].flags & LF_RET))
            bits_set(bk->uses, 0);
        break;
    case TM_GOTO:
    default:
        break;
    }
    back_apply(bk);
}

/* ---- CFG helpers ---- */

static uint32_t max_succs(const SirBody *b) {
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

/* Backward transfer through a whole block: OUT -> entry.  Stores the entry
 * sets in IN_LIVE/IN_DROP and, when PT_USE/PT_DROP are non-NULL, every point
 * set.  LIVE_WORK/DROP_WORK are scratch sets of the caller. */
static void transfer_block(const SirBody *b, SirBlock blk, const Back *proto,
                           const Bits *out_live, const Bits *out_drop,
                           Bits *in_live, Bits *in_drop,
                           Bits **pt_use, Bits **pt_drop,
                           Bits *live_work, Bits *drop_work) {
    const SirBlockData *bd = &b->blocks[blk];
    Back bk = *proto;
    uint32_t i;
    uint32_t term_pt = bd->first + bd->nstmt;

    bits_copy(live_work, out_live);
    bits_copy(drop_work, out_drop);
    bk.live = live_work;
    bk.drop = drop_work;

    /* Terminator point: state before the terminator. */
    back_term(b, &bd->term, &bk);
    if (pt_use && term_pt < b->npoints && pt_use[term_pt])
        bits_copy(pt_use[term_pt], live_work);
    if (pt_drop && term_pt < b->npoints && pt_drop[term_pt])
        bits_copy(pt_drop[term_pt], drop_work);

    /* Statements backwards. */
    for (i = bd->nstmt; i > 0; i--) {
        uint32_t si = i - 1;
        SirPt pt = bd->first + si;

        back_stmt(b, &bd->stmt[si], &bk);
        if (pt_use && pt < b->npoints && pt_use[pt])
            bits_copy(pt_use[pt], live_work);
        if (pt_drop && pt < b->npoints && pt_drop[pt])
            bits_copy(pt_drop[pt], drop_work);
    }
    if (in_live)
        bits_copy(in_live, live_work);
    if (in_drop)
        bits_copy(in_drop, drop_work);
}

/* ---- public entry ---- */

static Bits **alloc_bits_arr(Arena *a, uint32_t n, uint32_t width) {
    Bits **arr = (Bits **)arena_alloc(a, (size_t)(n ? n : 1u) * sizeof *arr);
    uint32_t i;

    if (!arr)
        return NULL;
    for (i = 0; i < n; i++)
        arr[i] = bits_new(a, width);
    return arr;
}

Live *live_compute(const SirBody *body) {
    Arena *ar, *sa;
    Live *lv;
    Back proto;
    Bits *succ_live, *succ_drop, *out_live, *out_drop, *in_live, *in_drop;
    Bits *cand_live, *cand_drop, *live_work, *drop_work;
    uint32_t *pfirst = NULL;
    SirBlock *plist = NULL;
    uint8_t *inq = NULL, *seen = NULL;
    uint32_t *queue = NULL;
    uint32_t qcap = 0, head = 0, tail = 0, qcount = 0;
    uint32_t nblocks, nlocals, npoints, msucc, i;
    SirBlock *succ = NULL;

    if (!body || !body->arena)
        return NULL;
    ar = body->arena;
    nblocks = body->nblocks;
    nlocals = body->nlocals;
    npoints = body->npoints;

    lv = (Live *)arena_alloc(ar, sizeof *lv);
    if (!lv)
        return NULL;
    memset(lv, 0, sizeof *lv);
    lv->body = body;
    lv->nlocals = nlocals;
    lv->nblocks = nblocks;
    lv->npoints = npoints;
    lv->use_in = alloc_bits_arr(ar, nblocks, nlocals);
    lv->use_out = alloc_bits_arr(ar, nblocks, nlocals);
    lv->drop_in = alloc_bits_arr(ar, nblocks, nlocals);
    lv->drop_out = alloc_bits_arr(ar, nblocks, nlocals);
    lv->pt_use = alloc_bits_arr(ar, npoints, nlocals);
    lv->pt_drop = alloc_bits_arr(ar, npoints, nlocals);
    if (!lv->use_in || !lv->use_out || !lv->drop_in || !lv->drop_out ||
        !lv->pt_use || !lv->pt_drop)
        return NULL;
    if (nblocks == 0 || nlocals == 0)
        return lv;

    sa = arena_new();
    if (!sa)
        return lv;
    memset(&proto, 0, sizeof proto);
    proto.nlocals = nlocals;
    proto.uses = bits_new(sa, nlocals);
    proto.kills = bits_new(sa, nlocals);
    proto.duses = bits_new(sa, nlocals);
    proto.dkills = bits_new(sa, nlocals);
    succ_live = bits_new(sa, nlocals);
    succ_drop = bits_new(sa, nlocals);
    out_live = bits_new(sa, nlocals);
    out_drop = bits_new(sa, nlocals);
    in_live = bits_new(sa, nlocals);
    in_drop = bits_new(sa, nlocals);
    cand_live = bits_new(sa, nlocals);
    cand_drop = bits_new(sa, nlocals);
    live_work = bits_new(sa, nlocals);
    drop_work = bits_new(sa, nlocals);

    inq = (uint8_t *)base_calloc_n(nblocks, 1, "liveness queue flags");
    seen = (uint8_t *)base_calloc_n(nblocks, 1, "liveness seen flags");
    qcap = nblocks + 1u;
    queue = (uint32_t *)base_calloc_n(qcap, sizeof *queue, "liveness queue");
    msucc = max_succs(body);
    succ = (SirBlock *)base_calloc_n(msucc ? msucc : 1u, sizeof *succ,
                                     "liveness succs");
    sir_preds(body, &pfirst, &plist);

    /* Seed every reachable block once so blocks with uses are considered
     * even before their entry gains a bit; unreachable blocks do not take
     * part. */
    {
        SirBlock *order = (SirBlock *)base_calloc_n(nblocks ? nblocks : 1u,
                                                    sizeof *order, "liveness rpo");
        uint32_t norder = 0;

        sir_rpo(body, order, &norder);
        for (i = 0; i < norder; i++)
            seen[order[i]] = 1;
        for (i = 0; i < norder; i++) {
            queue[tail++] = order[i];
            if (tail == qcap)
                tail = 0;
            inq[order[i]] = 1;
            qcount++;
        }
        free(order);
    }

    while (qcount > 0) {
        SirBlock blk = queue[head];
        uint32_t ns, j;
        bool changed = false;

        head++;
        if (head == qcap)
            head = 0;
        qcount--;
        inq[blk] = 0;

        bits_zero(succ_live);
        bits_zero(succ_drop);
        ns = sir_succs(body, blk, succ);
        for (j = 0; j < ns && j < msucc; j++) {
            SirBlock to = succ[j];

            if (to >= nblocks)
                continue;
            bits_or(succ_live, lv->use_in[to]);
            bits_or(succ_drop, lv->drop_in[to]);
        }
        bits_copy(out_live, succ_live);
        bits_copy(out_drop, succ_drop);

        transfer_block(body, blk, &proto, out_live, out_drop, in_live, in_drop,
                       NULL, NULL, live_work, drop_work);
        if (!bits_eq(in_live, lv->use_in[blk])) {
            bits_copy(lv->use_in[blk], in_live);
            changed = true;
        }
        if (!bits_eq(in_drop, lv->drop_in[blk])) {
            bits_copy(lv->drop_in[blk], in_drop);
            changed = true;
        }
        bits_copy(lv->use_out[blk], out_live);
        bits_copy(lv->drop_out[blk], out_drop);
        if (changed && pfirst) {
            for (j = pfirst[blk]; j < pfirst[blk + 1u]; j++) {
                SirBlock p = plist ? plist[j] : SIR_NONE;

                if (p == SIR_NONE || p >= nblocks || !seen[p] || inq[p])
                    continue;
                queue[tail++] = p;
                if (tail == qcap)
                    tail = 0;
                inq[p] = 1;
                qcount++;
            }
        }
    }

    /* Final recording pass: per-point sets and the exit sets. */
    for (i = 0; i < nblocks; i++) {
        uint32_t ns, j;

        if (!seen[i])
            continue;
        bits_zero(out_live);
        bits_zero(out_drop);
        ns = sir_succs(body, i, succ);
        for (j = 0; j < ns && j < msucc; j++) {
            SirBlock to = succ[j];

            if (to >= nblocks)
                continue;
            bits_or(out_live, lv->use_in[to]);
            bits_or(out_drop, lv->drop_in[to]);
        }
        bits_copy(lv->use_out[i], out_live);
        bits_copy(lv->drop_out[i], out_drop);
        transfer_block(body, i, &proto, out_live, out_drop, in_live, in_drop,
                       lv->pt_use, lv->pt_drop, live_work, drop_work);
        bits_copy(lv->use_in[i], in_live);
        bits_copy(lv->drop_in[i], in_drop);
    }

    (void)cand_live;
    (void)cand_drop;
    arena_free(sa);
    free(queue);
    free(seen);
    free(inq);
    free(succ);
    return lv;
}

/* ---- queries ---- */

static bool bit_local(const Bits *bs, uint32_t nlocals, uint32_t local) {
    return bs && local < nlocals && bits_test(bs, local);
}

bool live_use_at(const Live *live, SirPt pt, SirLocal local) {
    if (!live || pt >= live->npoints)
        return false;
    return bit_local(live->pt_use ? live->pt_use[pt] : NULL, live->nlocals, local);
}

bool live_drop_at(const Live *live, SirPt pt, SirLocal local) {
    if (!live || pt >= live->npoints)
        return false;
    return bit_local(live->pt_drop ? live->pt_drop[pt] : NULL, live->nlocals, local);
}

bool live_use_in(const Live *live, SirBlock blk, SirLocal local) {
    if (!live || blk >= live->nblocks)
        return false;
    return bit_local(live->use_in ? live->use_in[blk] : NULL, live->nlocals, local);
}

bool live_drop_in(const Live *live, SirBlock blk, SirLocal local) {
    if (!live || blk >= live->nblocks)
        return false;
    return bit_local(live->drop_in ? live->drop_in[blk] : NULL, live->nlocals, local);
}

bool live_use_out(const Live *live, SirBlock blk, SirLocal local) {
    if (!live || blk >= live->nblocks)
        return false;
    return bit_local(live->use_out ? live->use_out[blk] : NULL, live->nlocals, local);
}

bool live_drop_out(const Live *live, SirBlock blk, SirLocal local) {
    if (!live || blk >= live->nblocks)
        return false;
    return bit_local(live->drop_out ? live->drop_out[blk] : NULL, live->nlocals, local);
}

const Bits *live_pt_use_set(const Live *live, SirPt pt) {
    if (!live || pt >= live->npoints || !live->pt_use)
        return NULL;
    return live->pt_use[pt];
}

const Bits *live_pt_drop_set(const Live *live, SirPt pt) {
    if (!live || pt >= live->npoints || !live->pt_drop)
        return NULL;
    return live->pt_drop[pt];
}
