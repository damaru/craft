#ifndef SC_SEMA_DYNOBJ_H
#define SC_SEMA_DYNOBJ_H
#include "sema/reqs.h"

typedef struct DynBounds { uint8_t bits; const Region *outlives; } DynBounds;   /* outlives NULL when none */

typedef enum { OBJ_OK, OBJ_T_NOT_RECEIVER, OBJ_OWN_PARAMS, OBJ_OWN_CONSTRAINT, OBJ_MULTI_PARAM_REQ,
               OBJ_REQ_CONST_PARAM } ObjWhy;
bool dyn_object_safe(GenCtx *g, ReqId r, uint32_t *bad_op, ObjWhy *why);     /* E505 reported by the caller */
bool dyn_can_call(DynKind m, bool binding_is_var, SelfMode op);              /* false -> E003 */
bool dyn_consumes(DynKind m, SelfMode op);                                   /* dyn_own + self: own: payload moves, no vtable drop */

typedef struct VtEntry { uint32_t op; Decl fn; SelfMode self; } VtEntry;
typedef struct Vtable {
    ReqId req; const Type *payload; const Sat *sat;
    VtEntry *ents; uint32_t n; bool has_drop;
} Vtable;
Vtable *dyn_vtable(GenCtx *g, const Env *e, ReqId r, const Type *payload);   /* NULL if no implementation */

typedef enum { DCO_OK, DCO_NO_SAT, DCO_NOT_OBJECT_SAFE, DCO_BORROW_IN_OWN, DCO_BOUND, DCO_SHARED_TO_MUT, DCO_MODE } DynCoerceRes;
typedef struct DynCoerce { Vtable *vt; DynBounds bounds; } DynCoerce;
DynCoerceRes dyn_coerce(GenCtx *g, const Env *e, const Type *src, const Type *dyn_ty, DynCoerce *out,
                        const void *expr, Pos at);   /* records a DynOutlives for dyn_own(R + a) */
const Type *dyn_reborrow_type(GenCtx *g, const Type *dyn_ty, bool exclusive, const Region *b);   /* &d / ^d on dyn_mut/dyn_own (generics.md §5) */
DynBounds dyn_parse_bounds(GenCtx *g, const ReqId *bound_reqs, uint32_t n, const Region *rg);
#endif
