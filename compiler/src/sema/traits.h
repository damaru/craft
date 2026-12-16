#ifndef SC_SEMA_TRAITS_H
#define SC_SEMA_TRAITS_H

#include "sema/types.h"

bool ty_is_copy(TyCtx *tc, const Type *t);                 /* §9.8, Q77, Q184 */
bool ty_is_zeroable(TyCtx *tc, const Type *t);             /* §6.1, Q52 */
const Type *ty_zeroable_blame(TyCtx *tc, const Type *t);   /* first component that is not Zeroable, or NULL */
bool ty_needs_drop(TyCtx *tc, const Type *t);              /* §9.8 Drop, Q75 */
bool ty_is_gc_carrying(TyCtx *tc, const Type *t);          /* contains gc(...) at any depth, through fields and payloads via TyHost, or an ADF_GC_CARRYING declaration (memory.md §GC); M5 traced flag, M8 E214 */
bool ty_is_integer_req(const Type *t);                     /* Integer(T), Q179 */
bool ty_is_plain(TyCtx *tc, const Type *t);                /* Plain(T), ISS-682: no borrow, no GC, no Drop */
bool ty_is_castable_plain_enum(TyCtx *tc, const Type *t);  /* plain enum with at least one variant */
enum CastClass { CAST_NONE, CAST_INT_INT, CAST_INT_FLOAT, CAST_FLOAT_FLOAT, CAST_FLOAT_INT,
                 CAST_BOOL_INT, CAST_CHAR_INT, CAST_INT_CHAR, CAST_U8_CHAR, CAST_ENUM_INT,
                 CAST_PTR_ADD_CONST, CAST_UNSAFE };
enum CastClass cast_class(TyCtx *tc, const Type *from, const Type *to);   /* §4.8 table; CAST_NONE is E314 */

#endif
