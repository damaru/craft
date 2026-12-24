#ifndef SC_SEMA_LAYOUT_OPS_H
#define SC_SEMA_LAYOUT_OPS_H

#include "sema/types.h"           /* PrimKind */
typedef enum LayoutKind { LK_VOID, LK_PRIM, LK_PTR, LK_ARRAY, LK_STRUCT, LK_UNION, LK_ENUM,
                          LK_TUPLE, LK_SLICE, LK_STR, LK_FNPTR, LK_CLOSURE, LK_DYN,
                          LK_VEC, LK_MASK, LK_OPAQUE } LayoutKind;
enum { LP_PACKED = 1, LP_ALIGN = 2 };   /* pragmas bits (Q63) */
typedef struct LayoutTypeOps {
    void *cx;
    LayoutKind (*kind)(void *cx, const void *ty);
    PrimKind (*prim)(void *cx, const void *ty);
    const void *(*elem)(void *cx, const void *ty);                     /* array, slice, ptr and owner/borrow pointee */
    bool (*array_len)(void *cx, const void *ty, uint64_t *out);         /* false unless a CONST_VAL length */
    uint32_t (*nfields)(void *cx, const void *ty);                      /* struct, union, tuple */
    const void *(*field)(void *cx, const void *ty, uint32_t i);
    uint32_t (*nvariants)(void *cx, const void *ty);
    const void *(*variant_payload)(void *cx, const void *ty, uint32_t v);   /* one field or a tuple; NULL for void */
    uint32_t (*pragmas)(void *cx, const void *ty);                      /* LP_* */
    uint64_t (*align_req)(void *cx, const void *ty);                    /* pragma(align) value or 0 */
    bool (*closure_owned)(void *cx, const void *ty);                    /* true for own/gc closure (3 ptrs); NULL = 2 ptrs */
    bool (*atomic_value)(void *cx, const void *ty);                     /* true for Atomic(T): sc_atomicN_t storage */
} LayoutTypeOps;

#endif
