#ifndef SC_SEMA_DYN_CHECK_H
#define SC_SEMA_DYN_CHECK_H

#include "base.h"
#include "sema/types.h"

/* generics MD-2: the checker side of trait objects (spec/generics.md §5).

   The type-level library of generics (dynobj.h) owns object safety, the receiver
   table, reborrow, coercion and the vtable. This seam connects it to the type checker's
   coercion site (coerce.c), method/operation dispatch (method.c, call.c), the
   borrow operator (borrow.c) and the explicit `as` cast (cast.c), turning
   their outcomes into the E300/E003/E505 diagnostics the spec names. */

struct Tc;
struct HirExpr;
struct Req;
struct ReqOp;

/* Coerce an expression of type `have` into the trait-object type `want`
   (`&x` -> dyn_ref, `^x` -> dyn_mut, an owned value -> dyn_own).
   Returns 0 on success (the caller wraps the node) or the diagnostic code
   already reported, with e->ty set to the error type. */
unsigned tc_dyn_coerce_into(struct Tc *tc, struct HirExpr *e, const Type *have,
                            const Type *want);

/* `d.m(...)` on a trait-object receiver: resolve the operation through the
   requirement of the object's type, check the object's mode with
   dyn_can_call, apply the receiver adjustment, coerce the arguments and
   rewrite the call into an HK_REQCALL node (RQ_DYN). */
const Type *tc_dyn_method_call(struct Tc *tc, struct HirExpr *call, const Type *recv,
                               Sym name);

/* `R.op(d,...)` where the first value argument is a trait object of `R`. */
const Type *tc_dyn_qual_call(struct Tc *tc, struct HirExpr *call, const struct Req *r,
                             const struct ReqOp *op, uint32_t opi,
                             struct HirExpr *const *vals, uint32_t nval);

/* The type of `&d` / `^d` on a trait-object place (NULL for `^d` on dyn_ref). */
const Type *tc_dyn_reborrow_type(struct Tc *tc, const Type *dyn_ty, bool exclusive);

/* A trait-object coercion written as `as` (`&x as dyn_ref(a, R)`). Returns 0
   on success or the reported diagnostic code. */
unsigned tc_dyn_cast(struct Tc *tc, struct HirExpr *e, const Type *from, const Type *to);

#endif
