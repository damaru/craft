#ifndef SC_CHECK_OWN_INT_H
#define SC_CHECK_OWN_INT_H

/* M5 ownership dataflow internals (spec/borrow-checker.md §10.1-§10.3,
 * §10.7; compiler/docs/sir.md "Ownership dataflow").
 *
 * Private to the ownership tasks b10-b18.  `moves_run` (moves.c) drives a
 * forward fixed point over the reachable blocks in reverse postorder:
 * every block entry has one `OwnState` per local (`OwnInfo.entry`) and, for
 * a `Moved`/`Freed` entry state, the point that moved or released it
 * (`OwnInfo.move_site`).  `moves_xfer.c` transfers statements and
 * terminators, `moves_place.c` decides whole versus partial moves (Q36,
 * Q37, Q42, SI-066 destructuring), and `moves_join.c` combines states at
 * joins and records provenance.
 *
 * `OwnCx` carries the pass context and the scratch tables of one pass:
 * `out`/`out_site` hold block exit states for a pass that calls
 * `own_xfer_block` (elaboration uses them to find the Q82 inserted-drop
 * edges with `own_edge_inserts_drop`), `reach` is the reachable block mask,
 * and `dedupe` suppresses repeated E002 diagnostics for one `(local, move
 * site)` pair.  During the fixed-point iterations `report` is false: the
 * transfer functions still update states, but emit no diagnostics and count
 * no errors.  The final replay runs with `report` true and produces the
 * diagnostics in block/statement order. */

#include <stddef.h>
#include <stdio.h>

#include "base.h"
#include "arena.h"
#include "diag.h"
#include "sir/sir.h"
#include "sir/tyview.h"
#include "own.h"
#include "check.h"

typedef struct OwnCx {
    CheckCx *cx;                 /* may be NULL in a hand-built test */
    const SirBody *b;
    OwnInfo *own;
    Arena *arena;                /* the body arena, or NULL */
    bool report;                 /* emit diagnostics and count errors */
    uint32_t nerr;               /* diagnostics emitted in the report pass */
    OwnState *out;               /* [nblocks * nlocals] block exit states */
    SirPt *out_site;             /* [nblocks * nlocals] exit provenance */
    uint8_t *reach;              /* [nblocks] reachable from entry */
    uint64_t *dedupe;            /* (local << 32) | move_site keys */
    size_t ndedupe, capdedupe;
} OwnCx;

/* Context lifetime.  Allocates out/out_site/reach for B; returns false when
 * B or OWN is NULL or the tables cannot be sized.  own_ctx_free releases the
 * heap tables (never OWN itself). */
bool own_ctx_init(OwnCx *oc, CheckCx *cx, const SirBody *b, OwnInfo *own);
void own_ctx_free(OwnCx *oc);

/* ---- state and type helpers ---- */

/* True when LOCAL is ownership-tracked: an owner (`LF_OWNER`), an exclusive
 * view (`LF_EXCL_VIEW`), or any other non-Copy, non-void local (a move-only
 * value such as a `pragma(no_copy)` struct or closure).  Copy locals are
 * never tracked (their state stays OS_NONE). */
bool own_is_tracked(const SirBody *b, SirLocal local);
bool own_type_is_own(const SirBody *b, SirTy ty);       /* own(T) / own closure */
bool own_type_needs_drop(const SirBody *b, SirTy ty);
bool own_type_is_drop(const SirBody *b, SirTy ty);      /* direct Drop satisfaction */

/* Type of a place through the TyView; false when it cannot be computed. */
bool own_place_type(const SirBody *b, const SirPlace *p, SirTy *out);
bool own_place_is_whole_local(const SirPlace *p, SirLocal local);
SirLocal own_place_root_local(const SirBody *b, const SirPlace *p);

const char *own_state_name(OwnState st);                /* "none"/"owned"/"freed"/"moved" */

/* Initial state of a block entry from function entry: tracked arguments
 * start Owned, every other tracked local starts None.  SITE is set to
 * SIR_NONE throughout. */
void own_state_init(const OwnCx *oc, OwnState *state, SirPt *site);

/* Origin of the statement or terminator at point PT (for diagnostic notes).
 * Returns false when PT is SIR_NONE or outside the body. */
bool own_point_origin(const SirBody *b, SirPt pt, Pos *pos, HirId *hir);

/* ---- diagnostics (moves_xfer.c; b16 may refine the wording) ---- */

void own_report_e002(OwnCx *oc, Pos at, HirId hir, const char *fmt, ...);
void own_report_e012(OwnCx *oc, Pos at, HirId hir, const char *fmt, ...);
/* E002 for a use/borrow/move/free/drop of a Moved or Freed local; suppressed
 * when the same (LOCAL, SITE) pair was already reported.  WHAT is the verb
 * phrase ("use", "borrow", "move", "free", "drop", "consume", "write"). */
void own_report_moved(OwnCx *oc, SirLocal local, OwnState st, SirPt site,
                      Pos at, HirId hir, const char *what);

/* ---- place rules (moves_place.c) ---- */

typedef enum OwnMoveResult {
    OWN_MOVE_OK,             /* legal; no root-state change (part move/global) */
    OWN_MOVE_WHOLE,          /* legal whole-local move: mark root Moved */
    OWN_MOVE_REJECT          /* diagnosed E002; no state change */
} OwnMoveResult;

/* Checks a move operand of PLACE.  OP_FLAGS is the operand's SOF_* mask.
 * A whole-local move returns OWN_MOVE_WHOLE; a legal SOF_DESTRUCT part move
 * returns OWN_MOVE_OK; field/index/deref/borrow moves without SOF_DESTRUCT,
 * part moves through an index/deref/borrow, and moves into a type that
 * satisfies Drop report E002 and return OWN_MOVE_REJECT. */
OwnMoveResult own_place_move_check(OwnCx *oc, const SirPlace *p, uint8_t op_flags,
                                   const SirOrigin *org);

/* Checks the source place of ST_CONSUME: a whole local whose type does not
 * satisfy Drop (SI-066).  Returns false after reporting E002. */
bool own_place_consume_check(OwnCx *oc, const SirPlace *p, const SirOrigin *org);

/* Checks a free place: E012 for a non-own type, E002 for a field/index/deref
 * place.  Returns true only for a whole own local/global place. */
bool own_place_free_check(OwnCx *oc, const SirPlace *p, const SirOrigin *org);

/* ---- transfer (moves_xfer.c) ---- */

/* Apply one statement / terminator to STATE/SITE.  Diagnostics are emitted
 * only when OC->report is true; state transitions happen either way. */
void own_xfer_stmt(OwnCx *oc, const SirStmt *s, SirPt pt,
                   OwnState *state, SirPt *site);
void own_xfer_term(OwnCx *oc, const SirTerm *t, SirPt pt,
                   OwnState *state, SirPt *site);

/* Copy IN/IN_SITE to OUT/OUT_SITE and transfer every statement and the
 * terminator of block BLK. */
void own_xfer_block(OwnCx *oc, SirBlock blk, const OwnState *in,
                    const SirPt *in_site, OwnState *out, SirPt *out_site);

/* ---- joins and provenance (moves_join.c) ---- */

/* Joins one incoming state/site into DST_STATE/DST_SITE; returns true when
 * the state changed.  Provenance of a Moved/Freed result is the site of the
 * first non-Owned predecessor that contributed to the join. */
bool own_join_merge(OwnState *dst_state, SirPt *dst_site,
                    OwnState in_state, SirPt in_site);

/* True when an edge whose predecessor exit state is PRED_OUT into a join
 * with entry state JOIN_STATE requires an inserted static drop (Q82). */
bool own_edge_inserts_drop(OwnState join_state, OwnState pred_out);

/* True when SITE is the move/release provenance of a loop header's Moved
 * entry state for LOCAL (the back-edge loop wording). */
bool own_loop_provenance(const OwnCx *oc, SirLocal local, SirPt site,
                         SirBlock *header);

#endif /* SC_CHECK_OWN_INT_H */
