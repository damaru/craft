#ifndef SC_CHECK_OWN_H
#define SC_CHECK_OWN_H

/* M5 ownership state (M5a a03; spec/language.md, spec/borrow-checker.md
 * §10.7).  Ownership is tracked per root owner local (`LF_OWNER`), forward
 * over the CFG, with one finite lattice over `OwnState`:
 *
 *   OS_NONE   not an owner / not tracked (bottom for non-owners)
 *   OS_OWNED  the local holds a value that must be dropped
 *   OS_FREED  explicitly released (`free`, explicit `drop`)
 *   OS_MOVED  moved out, or the join of `Owned` and `Freed`
 *
 * `OS_FREED` and `OS_OWNED` are below `OS_MOVED`; the join table is
 * `own_join_tbl`, indexed `[a][b]` in the order of the `OwnState` enum.
 * `own_join` is the header-only lookup every ownership pass uses; `b13`
 * (moves_join.c) owns the move-site provenance kept beside the lattice.
 *
 * `OwnInfo` is indexed `entry[block * nlocals + local]`; `move_site` records
 * the point that moved or released a local, for diagnostics. */

#include "base.h"
#include "sir/sir.h"

typedef enum { OS_NONE, OS_OWNED, OS_FREED, OS_MOVED } OwnState;

/* 4x4 join table: row = a, column = b, both in OwnState order. */
static const uint8_t own_join_tbl[4][4] = {
    /* NONE   OWNED    FREED    MOVED */
    { OS_NONE, OS_OWNED, OS_FREED, OS_MOVED },    /* NONE  */
    { OS_OWNED, OS_OWNED, OS_MOVED, OS_MOVED },   /* OWNED */
    { OS_FREED, OS_MOVED, OS_FREED, OS_MOVED },   /* FREED */
    { OS_MOVED, OS_MOVED, OS_MOVED, OS_MOVED },   /* MOVED */
};

static inline OwnState own_join(OwnState a, OwnState b) {
    return (OwnState)own_join_tbl[(uint32_t)a][(uint32_t)b];
}

typedef struct { OwnState *entry; SirPt *move_site; } OwnInfo;   /* entry[block*nlocals+local] */

#endif
