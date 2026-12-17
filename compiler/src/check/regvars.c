/* M5c c18: region-variable allocation for one body (spec/borrow-checker.md
 * §10.6; compiler/docs/sir.md "Region inference" design item 1).
 *
 * Variable layout:
 *   0            static
 *   1..nuniv     universal lifetime parameters of body->sig (univ.c)
 *   next         one chunk of `local_nslots[l]` variables per local l, in
 *                canonical slot order from TyView.slots (one per slot
 *                occurrence; `local_var0[l] + j` is slot j)
 *   last         one scope-region variable per IN_SCOPE_ENTER terminator
 *                call, in block order
 *
 * `RG_NAMED` slots (`SRK_PARAM`) map to their universal variable through
 * `regions_slot_var`; a static slot maps to 0.  The allocated per-slot
 * variable of a named/static slot is seeded with the same bits as its
 * canonical region so a caller that indexes the slot chunk directly starts
 * from the right value; `SRK_ELIDED` slots are fresh local variables.
 *
 * `IN_SCOPE_ENTER` intrinsic calls (intrin.def IF_SCOPE_ENTER) are found in
 * TM_CALL terminators; one variable is reserved for each and the block-order
 * index maps it through `regions_scope_var`.  Filling the scope variable
 * with the points of its scope is the constraint pass's job (c12/e12). */

#include <stdlib.h>
#include <string.h>

#include "regvars.h"
#include "univ.h"

#include "sema/sema.h"
#include "sir/intrin.h"
#include "sir/tyview.h"

static Arena *reg_arena(const RegionCx *rcx, CheckCx *cx) {
    if (rcx && rcx->body && rcx->body->arena)
        return rcx->body->arena;
    if (cx && cx->sema && cx->sema->arena)
        return cx->sema->arena;
    if (cx && cx->s && cx->s->arena)
        return cx->s->arena;
    return NULL;
}

/* ---- slot-count queries over the TyView ---- */

/* The callback may either return the total count or truncate to cap.  Grow
 * CAP until the reported count fits strictly below CAP, so an exact-count
 * answer is distinguishable from a truncated one. */
static uint32_t tv_slot_count(const TyView *tv, SirTy ty) {
    uint32_t cap = 8;
    SirSlot *buf;
    uint32_t n;

    if (!tv || !tv->slots || !ty)
        return 0;
    buf = (SirSlot *)xmalloc((size_t)cap * sizeof *buf);
    for (;;) {
        n = tv->slots(tv->cx, ty, buf, cap);
        if (n < cap) {
            free(buf);
            return n;
        }
        if (cap > (1u << 29)) {
            free(buf);
            return n;
        }
        {
            uint32_t next = n > cap ? n : cap * 2u;

            if (next <= cap || next > (1u << 30))
                next = cap + 1u;
            if (next == cap || next > (1u << 30)) {
                free(buf);
                return n;
            }
            cap = next;
            buf = (SirSlot *)base_realloc_n(buf, cap, sizeof *buf,
                                            "region slot buffer");
        }
    }
}

static uint32_t tv_slot_get(const TyView *tv, SirTy ty, uint32_t slot,
                            SirSlot *out) {
    SirSlot stackbuf[16];
    SirSlot *buf = stackbuf;
    uint32_t need = slot + 1u;
    uint32_t n;

    if (out)
        memset(out, 0, sizeof *out);
    if (!tv || !tv->slots || !ty)
        return 0;
    if (need > 16)
        buf = (SirSlot *)xmalloc((size_t)need * sizeof *buf);
    n = tv->slots(tv->cx, ty, buf, need);
    if (slot < n && out)
        *out = buf[slot];
    if (buf != stackbuf)
        free(buf);
    return n;
}

/* ---- capacity table for growing RegionCx.val ---- */

/* RegionCx has no capacity field; keep the allocation size of val beside the
   pointer.  Entries are matched by both RCX and the current val pointer, so
   a reused stack address with a new array is treated as a fresh table. */
typedef struct VarCap {
    const RegionCx *rcx;
    const Bits *val;
    uint32_t cap;
} VarCap;

static VarCap *varcaps;
static size_t nvarcaps, capvarcaps;

static void varcap_set(const RegionCx *rcx, const Bits *val, uint32_t cap) {
    size_t i;

    for (i = 0; i < nvarcaps; i++) {
        if (varcaps[i].rcx == rcx) {
            varcaps[i].val = val;
            varcaps[i].cap = cap;
            return;
        }
    }
    if (nvarcaps == capvarcaps) {
        size_t cap2 = capvarcaps ? capvarcaps * 2 : 8;

        varcaps = (VarCap *)base_realloc_n(varcaps, cap2, sizeof *varcaps,
                                           "region var capacity table");
        capvarcaps = cap2;
    }
    varcaps[nvarcaps].rcx = rcx;
    varcaps[nvarcaps].val = val;
    varcaps[nvarcaps].cap = cap;
    nvarcaps++;
}

static uint32_t varcap_get(const RegionCx *rcx) {
    size_t i;

    for (i = 0; i < nvarcaps; i++) {
        if (varcaps[i].rcx == rcx && varcaps[i].val == rcx->val)
            return varcaps[i].cap;
    }
    return rcx->val ? rcx->nvars : 0;
}

RVar regions_new_vars(RegionCx *rcx, uint32_t n) {
    Arena *ar;
    Bits *old, *nv;
    uint32_t cap, need, newcap, first, i;

    if (!rcx)
        return SIR_NONE;
    first = rcx->nvars;
    if (n == 0)
        return first;
    if ((uint64_t)rcx->nvars + (uint64_t)n > (uint64_t)UINT32_MAX)
        return SIR_NONE;
    need = rcx->nvars + n;
    cap = varcap_get(rcx);
    if (need <= cap) {
        rcx->nvars = need;
        return first;
    }
    ar = reg_arena(rcx, NULL);
    if (!ar)
        return SIR_NONE;
    newcap = cap ? cap : 8u;
    while (newcap < need) {
        if (newcap > UINT32_MAX / 2u) {
            newcap = need;
            break;
        }
        newcap *= 2u;
    }
    nv = (Bits *)arena_alloc(ar, (size_t)newcap * sizeof *nv);
    if (!nv)
        return SIR_NONE;
    old = rcx->val;
    if (old) {
        uint32_t copy = cap < newcap ? cap : newcap;

        if (rcx->nvars < copy)
            copy = rcx->nvars;
        for (i = 0; i < copy; i++)
            nv[i] = old[i];
    }
    for (i = cap; i < newcap; i++) {
        Bits *b = bits_new(ar, rcx->nelem);

        nv[i] = *b;
    }
    rcx->val = nv;
    varcap_set(rcx, nv, newcap);
    rcx->nvars = need;
    return first;
}

/* ---- regions_alloc ---- */

static bool term_is_scope_enter(const SirTerm *t) {
    return t && t->kind == TM_CALL &&
           t->u.call.callee.kind == CL_INTRINSIC &&
           t->u.call.callee.intrinsic == (uint16_t)IN_SCOPE_ENTER;
}

void regions_alloc(RegionCx *rcx, CheckCx *cx) {
    SirBody *b;
    Arena *ar;
    const TyView *tv;
    uint32_t i, next, nscope = 0;
    uint64_t total_slots = 0, nvars64;
    SirSlot *slotbuf = NULL;
    uint32_t slotcap = 0;

    if (!rcx || !rcx->body)
        return;
    b = rcx->body;
    ar = reg_arena(rcx, cx);
    if (!ar)
        return;
    tv = b->tv;
    rcx->nuniv = univ_count(b->sig);
    if ((uint64_t)b->npoints + (uint64_t)rcx->nuniv > (uint64_t)UINT32_MAX)
        return;
    rcx->nelem = b->npoints + rcx->nuniv;

    if (b->nlocals) {
        rcx->local_var0 = (uint32_t *)arena_alloc(
            ar, (size_t)b->nlocals * sizeof *rcx->local_var0);
        rcx->local_nslots = (uint32_t *)arena_alloc(
            ar, (size_t)b->nlocals * sizeof *rcx->local_nslots);
        if (!rcx->local_var0 || !rcx->local_nslots)
            return;
    }
    for (i = 0; i < b->nlocals; i++) {
        uint32_t n = tv_slot_count(tv, b->locals[i].ty);

        rcx->local_nslots[i] = n;
        total_slots += n;
        if (total_slots > (uint64_t)UINT32_MAX)
            return;
    }
    for (i = 0; i < b->nblocks; i++)
        if (term_is_scope_enter(&b->blocks[i].term))
            nscope++;
    nvars64 = 1u + (uint64_t)rcx->nuniv + total_slots + (uint64_t)nscope;
    if (nvars64 > (uint64_t)UINT32_MAX)
        return;
    rcx->nvars = (uint32_t)nvars64;

    next = 1u + rcx->nuniv;
    for (i = 0; i < b->nlocals; i++) {
        rcx->local_var0[i] = next;
        next += rcx->local_nslots[i];
    }

    if (rcx->nvars > 0) {
        rcx->val = (Bits *)arena_alloc(ar, (size_t)rcx->nvars * sizeof *rcx->val);
        if (!rcx->val)
            return;
        for (i = 0; i < rcx->nvars; i++) {
            Bits *bits = bits_new(ar, rcx->nelem);

            rcx->val[i] = *bits;
        }
    }
    varcap_set(rcx, rcx->val, rcx->nvars);

    univ_init(rcx);

    /* Seed the allocated variable of every named or static slot with its
       canonical region.  Elided slots stay zeroed for liveness/constraints. */
    for (i = 0; i < b->nlocals; i++) {
        uint32_t n = rcx->local_nslots[i], j, got;

        if (n == 0)
            continue;
        if (n > slotcap) {
            slotbuf = (SirSlot *)base_realloc_n(slotbuf, n, sizeof *slotbuf,
                                                "region slot buffer");
            slotcap = n;
        }
        got = tv && tv->slots ? tv->slots(tv->cx, b->locals[i].ty, slotbuf, n) : 0;
        if (got > n)
            got = n;
        for (j = 0; j < got; j++) {
            uint32_t v = rcx->local_var0[i] + j;

            if (v >= rcx->nvars)
                continue;
            if (slotbuf[j].kind == (uint8_t)SRK_STATIC) {
                bits_copy(&rcx->val[v], &rcx->val[0]);
            } else if (slotbuf[j].kind == (uint8_t)SRK_PARAM &&
                       slotbuf[j].id < rcx->nuniv) {
                bits_copy(&rcx->val[v], &rcx->val[slotbuf[j].id + 1u]);
            }
        }
    }
    free(slotbuf);
}

RVar regions_slot_var(const RegionCx *rcx, SirLocal local, uint32_t slot) {
    SirSlot sl;
    uint32_t n;

    if (!rcx || !rcx->body || local >= rcx->body->nlocals ||
        !rcx->local_var0 || !rcx->local_nslots || slot >= rcx->local_nslots[local])
        return SIR_NONE;
    n = tv_slot_get(rcx->body->tv, rcx->body->locals[local].ty, slot, &sl);
    if (slot >= n)
        return rcx->local_var0[local] + slot;
    if (sl.kind == (uint8_t)SRK_STATIC)
        return 0;
    if (sl.kind == (uint8_t)SRK_PARAM && sl.id < rcx->nuniv)
        return sl.id + 1u;
    return rcx->local_var0[local] + slot;
}

RVar regions_scope_var(const RegionCx *rcx, SirBlock blk) {
    SirBody *b;
    uint64_t total_slots = 0;
    uint32_t i, rank = 0;
    uint64_t base;

    if (!rcx || !rcx->body)
        return SIR_NONE;
    b = rcx->body;
    if (blk >= b->nblocks)
        return SIR_NONE;
    for (i = 0; i < b->nlocals; i++)
        total_slots += rcx->local_nslots ? rcx->local_nslots[i] : 0;
    base = 1u + (uint64_t)rcx->nuniv + total_slots;
    for (i = 0; i <= blk; i++) {
        if (!term_is_scope_enter(&b->blocks[i].term))
            continue;
        if (i == blk)
            return (uint32_t)(base + rank);
        rank++;
    }
    return SIR_NONE;
}

uint32_t regions_scope_count(const RegionCx *rcx) {
    uint32_t i, n = 0;

    if (!rcx || !rcx->body)
        return 0;
    for (i = 0; i < rcx->body->nblocks; i++)
        if (term_is_scope_enter(&rcx->body->blocks[i].term))
            n++;
    return n;
}
