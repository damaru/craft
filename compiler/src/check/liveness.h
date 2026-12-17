#ifndef SC_CHECK_LIVENESS_H
#define SC_CHECK_LIVENESS_H

/* Backward local liveness for one SIR body (M5c c19;
 * spec/borrow-checker.md §10.5, §10.12 phase 3; `Live` in region.h).
 *
 * Two independent backward dataflows over the CFG, both over the set of
 * locals:
 *
 *   use-live   a local is use-live before a point when some path from that
 *              point reads it (an operand, a borrowed place, a projection
 *              index key, or the return slot at `RETURN`) before a whole
 *              local definition.
 *   drop-live  a local is drop-live before a point when some path from that
 *              point executes a `ST_DROP` of it before a definition; a drop
 *              only reads the drop-live slots selected by
 *              `TyView.drop_slots` (SI-067, c12), not every slot.
 *
 * A whole-local `ST_ASSIGN` (and `ST_STORAGE_LIVE`/`ST_STORAGE_DEAD`, and
 * the consuming `ST_FREE`/`ST_CONSUME` of a whole local) defines the local
 * and kills backlog liveness; a projected destination is a read of the root
 * and its index keys.  `ST_DROP` is a drop-live use and not a use-live.
 *
 * `live_compute` runs both fixed points over the final numbered CFG and
 * stores the block entry/exit sets plus the set live before every point
 * (`pt_use[pt]` / `pt_drop[pt]`, indexed by `SirPt`).  All storage lives in
 * the body arena; the result is valid as long as the `SirBody`.  The body
 * must be numbered (`sir_number`), and unreachable blocks are not part of
 * the result (their sets stay empty).
 *
 * `regions_liveness` (liveregions.c, c20) consumes `Live` and adds the live
 * points to the region values (`RegionCx.val`). */

#include "base.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "region.h"

struct Live {
    const SirBody *body;
    uint32_t nlocals, nblocks, npoints;
    Bits **use_in;      /* [nblocks] use-live at block entry */
    Bits **use_out;     /* [nblocks] use-live after the terminator */
    Bits **drop_in;     /* [nblocks] drop-live at block entry */
    Bits **drop_out;    /* [nblocks] drop-live after the terminator */
    Bits **pt_use;      /* [npoints] use-live before point pt */
    Bits **pt_drop;     /* [npoints] drop-live before point pt */
};

/* Compute use-live and drop-live for BODY (numbered).  Returns NULL when
 * BODY or its arena is NULL or allocation fails; the result is owned by the
 * body arena (no free function). */
Live *live_compute(const SirBody *body);

/* Point and block queries; false when out of range or no Live is given. */
bool live_use_at(const Live *live, SirPt pt, SirLocal local);
bool live_drop_at(const Live *live, SirPt pt, SirLocal local);
bool live_use_in(const Live *live, SirBlock blk, SirLocal local);
bool live_drop_in(const Live *live, SirBlock blk, SirLocal local);
bool live_use_out(const Live *live, SirBlock blk, SirLocal local);
bool live_drop_out(const Live *live, SirBlock blk, SirLocal local);

/* The full bitsets at a point (NULL when out of range or absent). */
const Bits *live_pt_use_set(const Live *live, SirPt pt);
const Bits *live_pt_drop_set(const Live *live, SirPt pt);

#endif /* SC_CHECK_LIVENESS_H */
