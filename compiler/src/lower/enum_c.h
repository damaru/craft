#ifndef SC_LOWER_ENUM_C_H
#define SC_LOWER_ENUM_C_H

/* Q200 / ISS-207: the C spelling of an enum discriminant.  An enum declared
   `: T` lowers to `typedef T' E;` and its variants are the literal values
   cast to T' (never C `enum` members, whose type is implementation-defined
   and restricted to `int`).  The helpers here are shared by the aggregate,
   variant and match emitters so all three spell the same value. */

#include <inttypes.h>

#include "base.h"
#include "lower/cconst.h"
#include "lower/cint.h"
#include "lower/cwriter.h"
#include "sema/enum_under.h"
#include "sema/types.h"

static inline IntKind enum_ik_of(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return IK_COUNT;
    switch ((PrimKind)t->prim) {
    case P_I8: return IK_I8;
    case P_I16: return IK_I16;
    case P_I32: return IK_I32;
    case P_I64: return IK_I64;
    case P_U8: return IK_U8;
    case P_U16: return IK_U16;
    case P_U32: return IK_U32;
    case P_U64: return IK_U64;
    case P_ISIZE: return IK_ISIZE;
    case P_USIZE: return IK_USIZE;
    case P_C_CHAR: return IK_C_CHAR;
    case P_C_SCHAR: return IK_C_SCHAR;
    case P_C_UCHAR: return IK_C_UCHAR;
    case P_C_SHORT: return IK_C_SHORT;
    case P_C_USHORT: return IK_C_USHORT;
    case P_C_INT: return IK_C_INT;
    case P_C_UINT: return IK_C_UINT;
    case P_C_LONG: return IK_C_LONG;
    case P_C_ULONG: return IK_C_ULONG;
    case P_C_LLONG: return IK_C_LLONG;
    case P_C_ULLONG: return IK_C_ULLONG;
    case P_C_SSIZE: return IK_C_SSIZE;
    case P_CHAR: return IK_CHAR;
    default: return IK_COUNT;
    }
}

/* The signed mathematical value of a discriminant bit pattern.  A `: T`
   signed enum carries its sign in the pattern; without `: T` a pattern whose
   sign bit is set is a written negative constant (the rule emit_bare_enum
   already used). */
static inline bool enum_disc_neg(const Type *under, uint64_t bits) {
    if (under && under->kind == TY_PRIM) {
        if (!prim_is_signed((PrimKind)under->prim))
            return false;
        return (int64_t)bits < 0;
    }
    return (int64_t)bits < 0;
}

static inline uint64_t enum_disc_mag(uint64_t bits, bool neg) {
    return neg ? (uint64_t)0 - bits : bits;
}

/* The literal cast to T' for a `: T` enum (`((uint8_t)3)`, `((int8_t)-1)`). */
static inline const char *enum_disc_lit(Cw *w, const Type *under, uint64_t bits) {
    IntKind ik = enum_ik_of(under);
    bool neg = enum_disc_neg(under, bits);

    if (ik == IK_COUNT)
        return NULL;
    return cint_lit(w, ik, enum_disc_mag(bits, neg), neg);
}


/* The C-side underlying type of an enum: its `: T`, or the fixed-width type
   the emitter chooses for out-of-int discriminants without `: T`.  NULL
   means the old by-count C enum representation. */
static inline const Type *enum_underlying_ty(TyCtx *tc, const TyHost *h,
                                             const Type *t) {
    PrimKind pk = enum_under_prim_type(h, t);

    if (pk == P_VOID || tc == NULL)
        return NULL;
    return ty_prim(tc, pk);
}

#endif
