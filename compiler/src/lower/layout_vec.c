#include "lower/layout.h"

/* SzAl stores size and alignment as uint32_t, so the product n * lane->size
   must fit; the operands are widened so the multiply itself cannot wrap. */
static bool mul_u32(uint32_t n, uint32_t k, uint32_t *out) {
    uint64_t v = (uint64_t)n * k;

    if (v > UINT32_MAX)
        return false;
    *out = (uint32_t)v;
    return true;
}

/* Q202: vec(T, N) has size N * sizeof(T) in both modes.  The alignment is
   alignof(T) for the portable struct lowering and the compiler's vector
   alignment (`vector_size`) otherwise. */
bool layout_vec(const SzAl *lane, uint32_t n, bool vector_size,
                uint32_t cc_vec_align, SzAl *out) {
    uint32_t size;

    if (lane == NULL || out == NULL)
        return false;
    if (lane->size == 0 || lane->align == 0 || n == 0)
        return false;
    if (vector_size && cc_vec_align == 0)
        return false;
    if (!mul_u32(n, lane->size, &size))
        return false;

    out->size = size;
    out->align = vector_size ? cc_vec_align : lane->align;
    return true;
}

/* Q202 portable mask: one byte per lane, alignment 1. */
bool layout_mask(uint32_t n, SzAl *out) {
    if (out == NULL || n == 0)
        return false;
    out->size = n;
    out->align = 1;
    return true;
}
