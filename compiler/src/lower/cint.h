#ifndef SC_LOWER_CINT_H
#define SC_LOWER_CINT_H

#include "base.h"
#include "base/arena.h"
#include "lower/layout.h"

typedef enum { IK_I8, IK_I16, IK_I32, IK_I64, IK_U8, IK_U16, IK_U32, IK_U64, IK_USIZE, IK_ISIZE, IK_CHAR,
               IK_C_CHAR, IK_C_SCHAR, IK_C_UCHAR, IK_C_SHORT, IK_C_USHORT, IK_C_INT, IK_C_UINT,
               IK_C_LONG, IK_C_ULONG, IK_C_LLONG, IK_C_ULLONG, IK_C_SSIZE, IK_COUNT } IntKind;
typedef struct { const char *ctype, *wide; const char *min_c, *max_c; int bits; bool is_signed; } CInt;

const CInt *cint_get(const LayoutModel *m, IntKind k);   /* wide: uint32_t or uint64_t, the unsigned type of >= 32 bits */

#endif
