#include "sema/pat.h"

#include <string.h>

#include "sema/tcfg.h"
#include "sema/types.h"

typedef struct PrimInfo {
    const char *name;
    unsigned bits;
    bool is_signed;
    bool exact;                       /* exact two's complement, not merely the C99 minimum */
    bool sizelike;                    /* C99 size_t/ptrdiff_t minimum: the sign covers the full width */
    bool integer;                     /* participates in integer-literal range checks */
} PrimInfo;

/* Fixed-width types have exact ranges.  The table carries the C99 minimum
   ranges (C99 5.2.4.2.1, 7.18.3) for usize/isize and the c_* types, used by
   prim_fits when no target layout is known (unit tests, early constant
   evaluation); prim_fits_tcfg checks the target's actual width and range
   (Q66, Q69).  c_char follows a signed plain char here; its target
   signedness belongs to the target layout model. */
static const PrimInfo prims[P_COUNT] = {
    [P_I8]      = { "i8",         8,  true,  true,  false, true },
    [P_I16]     = { "i16",        16, true,  true,  false, true },
    [P_I32]     = { "i32",        32, true,  true,  false, true },
    [P_I64]     = { "i64",        64, true,  true,  false, true },
    [P_U8]      = { "u8",         8,  false, true,  false, true },
    [P_U16]     = { "u16",        16, false, true,  false, true },
    [P_U32]     = { "u32",        32, false, true,  false, true },
    [P_U64]     = { "u64",        64, false, true,  false, true },
    [P_ISIZE]   = { "isize",      16, true,  false, true,  true },
    [P_USIZE]   = { "usize",      16, false, false, true,  true },
    [P_C_CHAR]  = { "c_char",     8,  true,  false, false, true },
    [P_C_SCHAR] = { "c_schar",    8,  true,  false, false, true },
    [P_C_UCHAR] = { "c_uchar",    8,  false, false, false, true },
    [P_C_SHORT] = { "c_short",    16, true,  false, false, true },
    [P_C_USHORT]= { "c_ushort",   16, false, false, false, true },
    [P_C_INT]   = { "c_int",      16, true,  false, false, true },
    [P_C_UINT]  = { "c_uint",     16, false, false, false, true },
    [P_C_LONG]  = { "c_long",     32, true,  false, false, true },
    [P_C_ULONG] = { "c_ulong",    32, false, false, false, true },
    [P_C_LLONG] = { "c_longlong", 64, true,  false, false, true },
    [P_C_ULLONG]= { "c_ulonglong",64, false, false, false, true },
    [P_C_SSIZE] = { "c_ssize",    16, true,  false, true,  true },
    [P_F32]     = { "f32",        32, true,  true,  false, false },
    [P_F64]     = { "f64",        64, true,  true,  false, false },
    [P_BOOL]    = { "bool",       1,  false, true,  false, false },
    [P_CHAR]    = { "char",       32, false, true,  false, false },
    [P_VOID]    = { "void",       0,  false, true,  false, false },
};

unsigned prim_bits_min(PrimKind p) {
    if ((unsigned)p >= (unsigned)P_COUNT)
        return 0;
    return prims[p].bits;
}

bool prim_is_signed(PrimKind p) {
    if ((unsigned)p >= (unsigned)P_COUNT)
        return false;
    return prims[p].is_signed && prims[p].integer;
}

static uint64_t umax(unsigned bits) {
    return bits >= 64 ? UINT64_MAX : (UINT64_MAX >> (64 - bits));
}

bool prim_fits(PrimKind p, bool neg, uint64_t mag) {
    const PrimInfo *pi;
    uint64_t lim, max;

    if ((unsigned)p >= (unsigned)P_COUNT)
        return false;
    pi = &prims[p];
    if (!pi->integer)
        return false;
    if (neg && mag == 0)
        neg = false;
    if (!pi->is_signed)
        return !neg && mag <= umax(pi->bits);

    if (pi->exact) {
        lim = 1ULL << (pi->bits - 1);
        max = lim - 1;
    } else if (pi->sizelike) {
        /* the sign covers the full width: -2^(n-1) .. 2^(n-1)-1 when signed */
        lim = pi->is_signed ? (1ULL << (pi->bits - 1)) : umax(pi->bits);
        max = pi->is_signed ? lim - 1 : lim;
    } else {
        lim = (1ULL << (pi->bits - 1)) - 1;   /* C99 minimum: +-(2^(n-1)-1) */
        max = lim;
    }
    return mag <= (neg ? lim : max);
}

/* Target width in bits for a target-dependent primitive.  The fixed-width
   types keep their exact widths; usize/isize and the c_* types take the
   width of the C type named by the target layout model (Q66, Q69). */
static unsigned prim_bits_tcfg(PrimKind p, const TargetCfg *cfg) {
    int idx = -1;

    if (!cfg)
        return prims[p].bits;
    switch (p) {
    case P_USIZE: idx = 10; break;
    case P_ISIZE: idx = 11; break;
    case P_C_CHAR: idx = 12; break;
    case P_C_SHORT: idx = 13; break;
    case P_C_INT: case P_C_UINT: idx = 14; break;
    case P_C_LONG: case P_C_ULONG: idx = 15; break;
    case P_C_LLONG: case P_C_ULLONG: idx = 16; break;
    case P_C_SSIZE: idx = 17; break;
    default:
        return prims[p].bits;
    }
    if (idx < 0 || idx >= 24 || cfg->prim[idx].size == 0)
        return prims[p].bits;
    return cfg->prim[idx].size * 8u;
}

bool prim_fits_tcfg(PrimKind p, bool neg, uint64_t mag, const TargetCfg *cfg) {
    const PrimInfo *pi;
    unsigned bits;
    uint64_t lim, max;

    if ((unsigned)p >= (unsigned)P_COUNT)
        return false;
    pi = &prims[p];
    if (!pi->integer)
        return false;
    if (!cfg || pi->exact)
        return prim_fits(p, neg, mag);
    if (neg && mag == 0)
        neg = false;
    bits = prim_bits_tcfg(p, cfg);
    if (bits == 0)
        return false;
    if (!pi->is_signed)
        return !neg && mag <= umax(bits);
    /* The target type's actual two's-complement range. */
    lim = bits >= 64 ? (1ULL << 63) : (1ULL << (bits - 1));
    max = lim - 1;
    return mag <= (neg ? lim : max);
}

const char *prim_name(PrimKind p) {
    if ((unsigned)p >= (unsigned)P_COUNT)
        return "?";
    return prims[p].name;
}

bool prim_by_name(const char *s, size_t n, PrimKind *out) {
    if (!s)
        return false;
    for (unsigned i = 0; i < (unsigned)P_COUNT; i++) {
        size_t len = strlen(prims[i].name);

        if (len == n && memcmp(s, prims[i].name, n) == 0) {
            if (out)
                *out = (PrimKind)i;
            return true;
        }
    }
    return false;
}

uint64_t pat_bias(const Type *intty, bool neg, uint64_t mag) {
    uint64_t v = neg ? 0 - mag : mag;

    if (intty && intty->kind == TY_PRIM && prim_is_signed((PrimKind)intty->prim))
        return v ^ (1ULL << 63);
    return v;
}
