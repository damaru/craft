/* borrowck e18: borrow of a temporary past its scope
 * (spec/language.md §7.5, Q140; spec/borrow-checker.md §10.5; compiler/docs/
 * sir.md "Ownership dataflow" temporaries; plan Design item 4).
 *
 * A temporary owner is an `LF_TEMP` local. Its storage ends at the
 * `ST_STORAGE_DEAD` of the temporary's scope (the enclosing statement, a
 * condition, or a match/for statement). A loan borrowing such a temporary
 * that is still in scope at that `StorageDead` escapes the temporary's
 * lifetime: E010, with a note suggesting a binding for the owner (Q140:
 * there is no `let` extension).
 *
 * The conflict pass consults `temps_loan_escapes` before the matrix check
 * so that the drop of the temporary at its scope end is reported as this
 * E010, not as a plain E001 drop-while-borrowed conflict. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "temps.h"

#include "base/codes.h"
#include "check/region.h"
#include "diag.h"
#include "intern.h"
#include "sir/bits.h"
#include "sir/tyview.h"
#include "sir/sir.h"

static bool point_pos(const SirBody *b, SirPt pt, Pos *out) {
    uint32_t blk;

    if (!b || pt == SIR_NONE)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (bd->first == SIR_NONE)
            continue;
        if (pt >= bd->first && pt < bd->first + bd->nstmt) {
            if (out)
                *out = bd->stmt[pt - bd->first].org.pos;
            return true;
        }
        if (pt == bd->first + bd->nstmt) {
            if (out)
                *out = bd->term.org.pos;
            return true;
        }
    }
    return false;
}

/* The temporary local LOAN borrows, or SIR_NONE when the loan's place is
 * not rooted at an LF_TEMP local. */
static SirLocal temp_source_of_loan(const SirBody *b, SirLoan loan) {
    const SirLoanInfo *li;
    uint32_t root;

    if (!b || !b->loans || loan >= b->nloans)
        return SIR_NONE;
    li = &b->loans[loan];
    if (li->flavor == (uint8_t)LV_GUARD)
        return SIR_NONE;
    if (li->place.base != (uint8_t)PB_LOCAL || li->place.id == SIR_NONE ||
        li->place.id >= b->nlocals)
        return SIR_NONE;
    /* Borrowing through a view held in a temporary is not a borrow of the
     * temporary's own storage. */
    root = li->place.proj ? li->place.nproj : 0;
    if (root > 0 && b->tv && b->tv->kind) {
        SirTyKind k = b->tv->kind(b->tv->cx, b->locals[li->place.id].ty);

        if (k == STK_REF || k == STK_MUT || k == STK_SLICE ||
            k == STK_SLICE_MUT || k == STK_STR || k == STK_DYN_REF ||
            k == STK_DYN_MUT || k == STK_GC || k == STK_PTR)
            return SIR_NONE;
    }
    if (!(b->locals[li->place.id].flags & LF_TEMP))
        return SIR_NONE;
    return li->place.id;
}

/* True when LOAN, rooted at temporary TEMP, is live at one of TEMP's
 * ST_STORAGE_DEAD points. */
static bool temp_loan_live_at_dead(const SirBody *b, const RegionCx *rcx,
                                   const LoanFlow *lf, SirLoan loan,
                                   SirLocal temp, SirPt *dead_pt) {
    uint32_t blk;

    if (!lf || !lf->in_scope_entry)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            SirPt pt;

            if (s->kind != (uint8_t)ST_STORAGE_DEAD ||
                s->u.local != temp)
                continue;
            pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + si;
            if (pt == SIR_NONE || !loan_in_scope(rcx, lf, loan, pt))
                continue;
            if (dead_pt)
                *dead_pt = pt;
            return true;
        }
    }
    return false;
}

bool temps_loan_escapes(const SirBody *b, const RegionCx *rcx,
                        const LoanFlow *lf, SirLoan loan) {
    SirLocal temp;

    if (!b || !rcx || rcx->body != b || !rcx->val || !lf)
        return false;
    if (loan >= b->nloans)
        return false;
    temp = temp_source_of_loan(b, loan);
    if (temp == SIR_NONE)
        return false;
    return temp_loan_live_at_dead(b, rcx, lf, loan, temp, NULL);
}

int temps_run(CheckCx *cx, SirBody *b, const RegionCx *rcx,
              const LoanFlow *lf) {
    uint32_t l;
    int errs = 0;

    if (!cx || !cx->diags || !b || !rcx || rcx->body != b ||
        !rcx->val || !lf || !lf->in_scope_entry)
        return 0;
    for (l = 0; l < b->nloans; l++) {
        SirLocal temp = temp_source_of_loan(b, l);
        SirPt dpt = SIR_NONE;
        Pos at, tpos;
        DiagId id;

        if (temp == SIR_NONE)
            continue;
        if (!temp_loan_live_at_dead(b, rcx, lf, l, temp, &dpt))
            continue;
        at = b->loans[l].org.pos;
        if ((at.file == 0 && at.off == 0) && !point_pos(b, b->loans[l].reserve, &at))
            at = b->pos;
        id = diag_add(cx->diags, SEV_ERROR, E_010, at,
                      "borrow of a temporary outlives the temporary's scope: the temporary owner is dropped at the end of its enclosing statement");
        tpos = b->locals[temp].pos;
        if ((tpos.file == 0 && tpos.off == 0) && !point_pos(b, dpt, &tpos))
            tpos = at;
        diag_note(cx->diags, id, tpos,
                  "bind the temporary's owner to a local variable (`const` or `var`) so the borrow can live longer");
        errs++;
    }
    return errs;
}
