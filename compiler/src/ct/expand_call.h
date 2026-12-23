#ifndef SC_CT_EXPAND_CALL_H
#define SC_CT_EXPAND_CALL_H

/* sema e20: the expansion driver. One entry interprets the result of a
   `comptime fn` call in the position that asked for it. The pos_kind values are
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
 * the registered function, not by a body. ct_intrinsic_is reports whether FN
 * is one; ct_intrinsic_callee resolves CALLEE and returns its definition when
 * it is one (used by the item and statement call sites in sema). */
bool    ct_intrinsic_is(const Sema *, const HirDef *);
HirDef *ct_intrinsic_callee(Sema *, HirScope *, const Node *callee);
/* The same for any compile-time function: a registered intrinsic first, then
 * an ordinary `comptime fn` (a macro returning a `token`/`decl` quote). The
 * statement and item call sites expand through this so a user-written
 * statement macro (`require_expr(...)`, `chk(...)`) expands in place; a call
 * to a run-time function is not a compile-time call and builds normally. */
HirDef *ct_ctfn_callee(Sema *, HirScope *, const Node *callee);

/* A `comptime fn` body is compile-time code: a call to another `comptime fn` there is a
   value, not a place to splice. hir_build_fn brackets the body with this
   so the expression-position call site leaves it alone. */
void ct_expand_ctfn(bool on);
bool ct_expand_ctfn_active(void);

/* True when argument I of a call to the `comptime fn` FN is received as
 * syntax rather than a value (a syntax refinement parameter of a user macro,
 * or an intrinsic's registered syntax argument). The HIR builder uses it to
 * keep such an argument's syntax unresolved: a field name or a keyword-shaped
 * operand is not a name in the caller's scope. */
bool ct_arg_is_syntax(Sema *s, const HirDef *fn, uint32_t i);

#endif

/* Expand one attached item attribute (`path!(...)` before an item). The
 * target item arrives as the macro's final `item` syntax argument; the
 * instantiated AST item list is returned through *OUT_NODE. */
int ct_expand_attr_item(Sema *, HirUnit *, HirScope *, const Node *, const Node *,
                        const Node **);
