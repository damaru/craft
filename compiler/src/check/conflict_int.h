#ifndef SC_CHECK_CONFLICT_INT_H
#define SC_CHECK_CONFLICT_INT_H

/* Private interface between the conflict pass (conflict.c, e15) and its
 * special rules (conflict_rules.c, e16).  The public entry point remains
 * `conflict_run` in check.h. */

#include <stddef.h>

#include "base.h"
#include "diag.h"
#include "sir/sir.h"
#include "access.h"
#include "check.h"
#include "region.h"

/* One dedupe record for diagnostics emitted by the conflict pass. */
typedef struct ConflictDiagKey {
    unsigned code;
    FileId file;
    uint32_t off;
    uint32_t cls;
    SirLoan loan;
    SirPt site;
} ConflictDiagKey;

typedef struct ConflictCtx {
    CheckCx *cx;
    const SirBody *b;
    const RegionCx *rcx;
    const LoanFlow *lf;
    Diags *diags;
    int errs;
    uint32_t nloans;
    uint8_t *loan_rejected;             /* [nloans]: static rule rejected loan */
    RVar *loan_var;                     /* [nloans]: loan region variable or SIR_NONE */
    const Bits *cur_init;               /* [0,nlocals) initialized; [nlocals,2*nlocals) storage started */
    const uint32_t *write_counts;       /* whole-local writes per local in the body */
    uint8_t *init_origin_set;           /* [nlocals]: first write origin recorded */
    Pos *init_origin_pos;               /* [nlocals] */
    HirId *init_origin_hir;             /* [nlocals] */
    SirPt cur_pt;                       /* point being checked */
    const SirTerm *cur_term;            /* terminator being checked, else NULL */
    ConflictDiagKey *seen;
    size_t nseen, capseen;
} ConflictCtx;

/* Emit a deduplicated diagnostic.  Returns true when it was emitted. */
bool conflict_emit(ConflictCtx *ctx, unsigned code, Pos at, uint32_t cls,
                   SirLoan loan, const char *fmt, ...);
/* Static-rule convenience wrapper (loan = SIR_NONE). */
bool conflict_emit_static(ConflictCtx *ctx, unsigned code, Pos at,
                          uint32_t cls, const char *fmt, ...);

/* Format a place as `name.f[*].*#vN`. */
void conflict_place_name(const SirBody *b, const SirPlace *p, char *buf,
                         size_t cap);

/* Find the source position of a point; false when the point is absent. */
bool conflict_point_pos(const SirBody *b, SirPt pt, Pos *out);

/* Static place rules of conflict_rules.c.  Returns true when the access was
 * rejected by a rule (so the matrix check is suppressed for it). */
bool conflict_rules_access(ConflictCtx *ctx, const Access *a);
/* Call-terminator rules (`self: mut` through a shared receiver, ...). */
void conflict_rules_call(ConflictCtx *ctx, const SirTerm *t, bool in_unsafe);

#endif /* SC_CHECK_CONFLICT_INT_H */
