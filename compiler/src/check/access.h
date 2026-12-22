#ifndef SC_CHECK_ACCESS_H
#define SC_CHECK_ACCESS_H

/* Place accesses of one SIR statement or terminator (borrowck e14;
 * spec/borrow-checker.md §10.4, §10.12 phase 4; compiler/docs/sir.md
 * "Region inference" item 8).
 *
 * `access_stmt` and `access_term` append the ordered place accesses of one
 * point to an `AccessList`. The order is the evaluation order of
 * spec/language.md §7.5: the subexpressions of a destination place (index
 * keys), then the rvalue operands left to right, then the store; for a call
 * the callee value, the arguments left to right, the activation of the
 * two-phase loans listed in `activate[]`, and the result store.
 *
 * Actions map to the conflict matrix of spec/borrow-checker.md §10.4:
 *   ACC_READ, ACC_WRITE, ACC_MOVE, ACC_FREE, ACC_DROP,
 *   ACC_BORROW_SHARED, ACC_BORROW_MUT (an exclusive borrow formed now),
 *   ACC_BORROW_RESERVED (a two-phase loan formed on a call's behalf; the
 *   matrix treats it as Shared and its formation only needs no live Mut
 *   loan), and ACC_ACTIVATE (the activation of a two-phase loan at a call
 *   terminator, checked as an exclusive borrow of its place against every
 *   other live loan).
 *
 * This header is private to the checker. */

#include "base.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "vec.h"

typedef enum {
    ACC_READ = 0,
    ACC_WRITE,
    ACC_MOVE,
    ACC_FREE,
    ACC_DROP,
    ACC_BORROW_SHARED,
    ACC_BORROW_MUT,
    ACC_BORROW_RESERVED,
    ACC_ACTIVATE
} AccessAction;

typedef struct Access {
    uint8_t action;             /* AccessAction */
    uint8_t bor_kind;           /* SB_SHARED/SB_MUT/SB_MUT_2PHASE for a borrow/activation, else 0 */
    uint8_t in_unsafe;          /* point is inside an `unsafe` region */
    SirPlace place;             /* accessed place (for ACC_ACTIVATE the loan's place) */
    SirLoan loan;               /* loan created by a borrow or activated; else SIR_NONE */
    SirTy ty;                   /* type of the accessed place, when known */
    Pos pos;                    /* source position of the enclosing point */
    HirId hir;                  /* HIR id of the enclosing point */
    const SirOrigin *org;       /* origin of the enclosing statement or terminator */
} Access;

typedef VEC(Access) AccessList;

/* Append the accesses of statement S (in evaluation order) to OUT. */
void access_stmt(const SirBody *b, const SirStmt *s, bool in_unsafe,
                 AccessList *out);
/* Append the accesses of terminator T (in evaluation order) to OUT. */
void access_term(const SirBody *b, const SirTerm *t, bool in_unsafe,
                 AccessList *out);

void access_list_free(AccessList *list);

/* Place helpers shared by the conflict and rule passes. */
bool  access_place_present(const SirBody *b, const SirPlace *p);
SirTy access_place_type(const SirBody *b, const SirPlace *p);

/* Loan formation kinds. */
bool    access_loan_two_phase(const SirBody *b, SirLoan l);
uint8_t access_borrow_action(uint8_t sb_kind);
const char *access_action_name(uint8_t action);
const char *access_borrow_name(uint8_t sb_kind);

/* Loan state transfer of one statement / terminator, mirroring the loan
 * flow of loanscope.c: an `RV_REF` adds its loan (immediate loans are
 * active at once, two-phase loans stay reserved), an assignment to a
 * deref-bearing prefix of a loan's place kills the loan, and a call
 * terminator activates the loans in its `activate[]` list that are in
 * scope. */
void access_apply_stmt_loans(const SirBody *b, const SirStmt *s, Bits *scope,
                             Bits *active);
void access_apply_term_loans(const SirBody *b, const SirTerm *t, Bits *scope,
                             Bits *active);

/* True when DST is a prefix of LOAN_PLACE that goes through a PJ_DEREF
 * projection (the loan-kill rule of loanscope.c). */
bool access_place_deref_prefix(const SirPlace *loan_place, const SirPlace *dst);

#endif /* SC_CHECK_ACCESS_H */
