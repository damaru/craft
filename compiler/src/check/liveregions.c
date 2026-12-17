/* M5c c20: liveness constraints into region values (spec/borrow-checker.md
 * §10.5; compiler/docs/sir.md "Region inference" item 3).
 *
 * For every point P of the final numbering:
 *   - for every local X use-live before P, P is added to every slot region
 *     of X (`RegionsCx.val[slot_var]`);
 *   - for every local X that is drop-live before P and not use-live, P is
 *     added only to the slot regions whose `TyView.drop_slots` mask bit is 1
 *     (SI-067: lifetime parameters of types with a `Drop` satisfaction,
 *     recursively, with `may_dangle`; leaf borrows use no lifetime on drop).
 *
 * Slot variables follow the allocation layout of `regions_alloc` (c18):
 * static maps to variable 0, a named lifetime slot to its universal
 * variable (1 + id), and an elided slot to `local_var0[local] + slot`.  The
 * function only mutates `RegionCx.val` and never allocates region
 * variables. */

#include <stdlib.h>
#include <string.h>

#include "region.h"
#include "liveness.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "sir/tyview.h"

/* Region variable for slot SLOT of LOCAL. */
static RVar slot_var(const RegionCx *rcx, SirLocal local, uint32_t slot,
                     const SirSlot *sl) {
    const SirBody *b = rcx->body;

    if (!b || !sl || local >= b->nlocals || !rcx->local_var0 ||
        !rcx->local_nslots || slot >= rcx->local_nslots[local])
        return SIR_NONE;
    if (sl->kind == (uint8_t)SRK_STATIC)
        return 0;
    if (sl->kind == (uint8_t)SRK_PARAM && sl->id < rcx->nuniv)
        return sl->id + 1u;
    return rcx->local_var0[local] + slot;
}

static uint32_t tv_slot_count(const TyView *tv, SirTy ty) {
    uint32_t cap = 8, n;
    SirSlot *buf;

    if (!tv || !tv->slots || !ty)
        return 0;
    buf = (SirSlot *)xmalloc((size_t)cap * sizeof *buf);
    for (;;) {
        n = tv->slots(tv->cx, ty, buf, cap);
        if (n < cap || cap > (1u << 29)) {
            free(buf);
            return n;
        }
        {
            uint32_t next = cap * 2u;

            if (next <= cap || next > (1u << 30)) {
                free(buf);
                return n;
            }
            cap = next;
            buf = (SirSlot *)base_realloc_n(buf, cap, sizeof *buf, "slot buffer");
        }
    }
}

void regions_liveness(RegionCx *rcx, const Live *live) {
    const SirBody *b;
    const TyView *tv;
    uint32_t local, npoints, pt;
    uint32_t total_slots = 0;
    uint32_t *slot_off = NULL;
    RVar *slot_vars = NULL;
    uint8_t *drop_mask = NULL;
    uint32_t *drop_off = NULL;

    if (!rcx || !rcx->body || !live || !rcx->val || rcx->nvars == 0)
        return;
    if (!rcx->local_var0 || !rcx->local_nslots || !live->nlocals)
        return;
    b = rcx->body;
    tv = b->tv;
    npoints = live->npoints < b->npoints ? live->npoints : b->npoints;

    /* Precompute slot variables and drop masks for every local. */
    slot_off = (uint32_t *)base_calloc_n(b->nlocals ? b->nlocals : 1u,
                                         sizeof *slot_off, "liveness slot offsets");
    drop_off = (uint32_t *)base_calloc_n(b->nlocals ? b->nlocals : 1u,
                                         sizeof *drop_off, "liveness drop offsets");
    for (local = 0; local < b->nlocals; local++)
        total_slots += rcx->local_nslots[local];
    slot_vars = (RVar *)base_calloc_n(total_slots ? total_slots : 1u,
                                      sizeof *slot_vars, "liveness slot vars");
    drop_mask = (uint8_t *)base_calloc_n(total_slots ? total_slots : 1u, 1,
                                         "liveness drop mask");
    {
        uint32_t at = 0, dat = 0;

        for (local = 0; local < b->nlocals; local++) {
            uint32_t nslots = rcx->local_nslots[local], j;
            SirTy ty = b->locals[local].ty;
            uint32_t have = tv_slot_count(tv, ty);
            SirSlot *slots = NULL;

            slot_off[local] = at;
            drop_off[local] = dat;
            if (nslots == 0)
                continue;
            slots = (SirSlot *)base_calloc_n(nslots, sizeof *slots,
                                             "liveness slots");
            if (tv && tv->slots && ty)
                (void)tv->slots(tv->cx, ty, slots, nslots);
            {
                uint32_t cap = have < nslots ? have : nslots;

                if (tv && tv->drop_slots && ty && cap)
                    (void)tv->drop_slots(tv->cx, ty, drop_mask + dat, cap);
            }
            for (j = 0; j < nslots; j++) {
                RVar v = slot_var(rcx, local, j, &slots[j]);

                slot_vars[at + j] = (j < have) ? v : SIR_NONE;
            }
            free(slots);
            at += nslots;
            dat += nslots;
        }
    }

    for (pt = 0; pt < npoints; pt++) {
        const Bits *use = live->pt_use ? live->pt_use[pt] : NULL;
        const Bits *drop = live->pt_drop ? live->pt_drop[pt] : NULL;
        uint32_t l;

        if (use) {
            for (l = bits_next(use, 0); l < use->n && l < b->nlocals;
                 l = bits_next(use, l + 1)) {
                uint32_t nslots = rcx->local_nslots[l], j;

                if (l >= live->nlocals)
                    continue;
                for (j = 0; j < nslots; j++) {
                    RVar v = slot_vars[slot_off[l] + j];

                    if (v != SIR_NONE && v < rcx->nvars)
                        bits_set(&rcx->val[v], pt);
                }
            }
        }
        if (drop) {
            for (l = bits_next(drop, 0); l < drop->n && l < b->nlocals;
                 l = bits_next(drop, l + 1)) {
                uint32_t nslots = rcx->local_nslots[l], j;

                if (l >= live->nlocals)
                    continue;
                if (use && bits_test(use, l))
                    continue;                   /* use-live added all slots */
                for (j = 0; j < nslots; j++) {
                    RVar v;

                    if (!drop_mask[drop_off[l] + j])
                        continue;
                    v = slot_vars[slot_off[l] + j];
                    if (v != SIR_NONE && v < rcx->nvars)
                        bits_set(&rcx->val[v], pt);
                }
            }
        }
    }

    free(drop_mask);
    free(slot_vars);
    free(drop_off);
    free(slot_off);
}
