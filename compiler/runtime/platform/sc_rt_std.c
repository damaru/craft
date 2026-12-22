/* Craft stdlib allocation wrappers for the modular (SIR) runtime link.
 *
 * The monolithic libcraft.a carries craft_rt.c, which defines sc_alloc/
 * sc_free and these wrappers together.  A modular link uses libsc_platform.a
 * for hosted support but does not include libcraft.a; the generated stdlib
 * units (vec/str/...) only need these checked allocation helpers plus the
 * raw-slice constructor, so they live here without dragging in the trap
 * implementation already supplied by libsc_trap.a. */

#define _DEFAULT_SOURCE 1

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef union ScStdHdr {
    long double align_ld;
    void *align_ptr;
    uint64_t align_u64;
    struct {
        size_t bytes;
    } h;
} ScStdHdr;

void *sc_rt_alloc(size_t n, size_t elem_size)
{
    size_t total;
    ScStdHdr *hd;

    if (elem_size != 0 && n > SIZE_MAX / elem_size)
        return NULL;
    total = n * elem_size;
    if (total > SIZE_MAX - sizeof *hd)
        return NULL;
    hd = (ScStdHdr *)malloc(sizeof *hd + (total ? total : 1));
    if (!hd)
        return NULL;
    hd->h.bytes = total;
    return (void *)(hd + 1);
}

void *sc_rt_realloc(void *p, size_t new_n, size_t elem_size)
{
    size_t new_total;
    ScStdHdr *old_hd, *new_hd;
    size_t old_total;
    void *q;

    if (elem_size != 0 && new_n > SIZE_MAX / elem_size)
        return NULL;
    new_total = new_n * elem_size;
    if (!p) {
        if (new_total == 0)
            return NULL;
        return sc_rt_alloc(new_n, elem_size);
    }
    old_hd = (ScStdHdr *)p - 1;
    old_total = old_hd->h.bytes;
    if (new_total == 0) {
        free(old_hd);
        return NULL;
    }
    if (new_total > SIZE_MAX - sizeof *new_hd)
        return NULL;
    new_hd = (ScStdHdr *)malloc(sizeof *new_hd + new_total);
    if (!new_hd)
        return NULL;
    new_hd->h.bytes = new_total;
    q = (void *)(new_hd + 1);
    memcpy(q, p, old_total < new_total ? old_total : new_total);
    free(old_hd);
    return q;
}

void sc_rt_free(void *p)
{
    if (p)
        free((ScStdHdr *)p - 1);
}

typedef struct {
    uint8_t *ptr;
    size_t len;
} ScStdSliceU8;

ScStdSliceU8 sc_slice_from_raw_u8(const uint8_t *p, size_t len)
{
    ScStdSliceU8 r;

    r.ptr = (uint8_t *)p;
    r.len = len;
    return r;
}

/* Constant-time byte-slice equality barrier (spec/lib/hash.md Q172). */
int sc_ct_eq(const uint8_t *a, const uint8_t *b, size_t n)
{
    volatile uint8_t diff = 0;
    size_t i;

    for (i = 0; i < n; i++)
        diff = (uint8_t)(diff | (uint8_t)(a[i] ^ b[i]));
    return diff == 0 ? 1 : 0;
}
