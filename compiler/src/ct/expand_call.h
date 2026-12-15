#ifndef SC_CT_EXPAND_CALL_H
#define SC_CT_EXPAND_CALL_H

/* M2e e20: the expansion driver.  One entry interprets the result of a
   `comptime fn` call in the position that asked for it.  The pos_kind values are
   the ones stored in Expansion.pos_kind; no such enum existed before this
   file, so the numbering is fixed here. */
#include "ct.h"

typedef enum CtPos {
    CT_POS_EXPR = 0,
    CT_POS_TYPE,
    CT_POS_STMT,
    CT_POS_ITEM
} CtPos;

int  ct_expand_call(Sema *, Expansion *);

/* An intrinsic (`comptime fn` declaration with no body in a provided unit) is run by
 * the registered function, not by a body.  ct_intrinsic_is reports whether FN
 * is one; ct_intrinsic_callee resolves CALLEE and returns its definition when
 * it is one (used by the item and statement call sites in sema). */
bool    ct_intrinsic_is(const Sema *, const HirDef *);
HirDef *ct_intrinsic_callee(Sema *, HirScope *, const Node *callee);
/* The same for any compile-time function: a registered intrinsic first, then
 * an ordinary `comptime fn` (a macro returning a `token`/`decl` quote).  The
 * statement and item call sites expand through this so a user-written
 * statement macro (`require_expr(...)`, `chk(...)`) expands in place; a call
 * to a run-time function is not a compile-time call and builds normally. */
HirDef *ct_ctfn_callee(Sema *, HirScope *, const Node *callee);

/* A `comptime fn` body is compile-time code: a call to another `comptime fn` there is a
   value, not a place to splice.  hir_build_fn brackets the body with this
   so the expression-position call site leaves it alone. */
void ct_expand_ctfn(bool on);
bool ct_expand_ctfn_active(void);

#endif
