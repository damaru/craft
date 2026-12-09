#ifndef SC_LOWER_LAYOUT_H
#define SC_LOWER_LAYOUT_H

#include "base.h"
#include "base/arena.h"
#include "sema/layout_ops.h"
#include "sema/tcfg.h"

typedef enum { LP_I8, LP_I16, LP_I32, LP_I64, LP_F32, LP_F64, LP_BOOL, LP_CHAR, LP_PTR, LP_FNPTR, LP_USIZE, LP_ISIZE,
               LP_C_CHAR, LP_C_SHORT, LP_C_INT, LP_C_LONG, LP_C_LLONG, LP_C_SSIZE, LP_COUNT } LayoutPrim;

typedef struct { uint32_t size, align; } SzAl;
typedef struct LayoutModel { SzAl p[LP_COUNT]; bool c_char_signed, has_c_ssize; uint32_t max_align; } LayoutModel;

void layout_model_from(const TargetCfg *c, LayoutModel *out);

typedef struct { uint64_t size, align; uint64_t *off; size_t n; } Layout;   /* off: field offsets, arena-owned */
typedef struct { bool packed; uint32_t align; } LayoutAttr;                 /* align 0 = none */

bool layout_struct(const LayoutModel *m, const SzAl *items, size_t n, LayoutAttr at, Arena *a, Layout *out);
bool layout_union(const LayoutModel *m, const SzAl *items, size_t n, Layout *out);
bool layout_enum(const LayoutModel *m, size_t nvariants, const SzAl *tag, const Layout *payload, Arena *a, Layout *out);
bool layout_vec(const SzAl *lane, uint32_t n, bool vector_size, uint32_t cc_vec_align, SzAl *out);
bool layout_mask(uint32_t n, SzAl *out);
bool layout_array(const SzAl *elem, uint64_t n, SzAl *out);
bool layout_type(const LayoutModel *m, const LayoutTypeOps *ops, const void *ty, Arena *a, Layout *out);

typedef enum { IK_I8, IK_I16, IK_I32, IK_I64, IK_U8, IK_U16, IK_U32, IK_U64, IK_USIZE, IK_ISIZE, IK_CHAR,
               IK_C_CHAR, IK_C_SCHAR, IK_C_UCHAR, IK_C_SHORT, IK_C_USHORT, IK_C_INT, IK_C_UINT,
               IK_C_LONG, IK_C_ULONG, IK_C_LLONG, IK_C_ULLONG, IK_C_SSIZE, IK_COUNT } IntKind;

typedef struct { const char *ctype, *wide; const char *min_c, *max_c; int bits; bool is_signed; } CInt;

const CInt *cint_get(const LayoutModel *m, IntKind k);

#endif
