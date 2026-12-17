#ifndef SC_SIR_BITS_H
#define SC_SIR_BITS_H

/* Fixed-size bitset over [0, n); header-only so every SIR pass and check
 * pass shares one implementation.  All operations are O(n / 64).
 *
 * bits_next(b, from) returns the smallest set bit >= from, or b->n when no
 * such bit exists, so iteration is:
 *     for (uint32_t i = bits_next(b, 0); i < b->n; i = bits_next(b, i + 1)) ...
 */

#include "base.h"
#include "arena.h"

typedef struct { uint64_t *w; uint32_t n; } Bits;   /* n = number of bits; w has (n + 63) / 64 words */

static inline Bits *bits_new(Arena *a, uint32_t n) {
    uint32_t nw = (n + 63u) / 64u;
    Bits *b = (Bits *)arena_alloc(a, sizeof(Bits));
    b->n = n;
    b->w = (uint64_t *)arena_alloc(a, (size_t)(nw ? nw : 1u) * sizeof(uint64_t));   /* zeroed */
    return b;
}

static inline void bits_set(Bits *b, uint32_t i) {
    if (i < b->n) b->w[i >> 6] |= (uint64_t)1 << (i & 63u);
}

static inline void bits_clear(Bits *b, uint32_t i) {
    if (i < b->n) b->w[i >> 6] &= ~((uint64_t)1 << (i & 63u));
}

static inline bool bits_test(const Bits *b, uint32_t i) {
    return i < b->n && (b->w[i >> 6] & ((uint64_t)1 << (i & 63u))) != 0;
}

/* dst |= src; returns true when a bit in dst changed. */
static inline bool bits_or(Bits *dst, const Bits *src) {
    uint32_t n = dst->n < src->n ? dst->n : src->n;
    uint32_t nw = (n + 63u) / 64u;
    bool changed = false;
    for (uint32_t i = 0; i < nw; i++) {
        uint64_t v = dst->w[i] | src->w[i];
        if (v != dst->w[i]) { dst->w[i] = v; changed = true; }
    }
    return changed;
}

/* dst &= ~src; returns true when a bit in dst changed. */
static inline bool bits_and_not(Bits *dst, const Bits *src) {
    uint32_t n = dst->n < src->n ? dst->n : src->n;
    uint32_t nw = (n + 63u) / 64u;
    bool changed = false;
    for (uint32_t i = 0; i < nw; i++) {
        uint64_t v = dst->w[i] & ~src->w[i];
        if (v != dst->w[i]) { dst->w[i] = v; changed = true; }
    }
    return changed;
}

static inline void bits_copy(Bits *dst, const Bits *src) {
    uint32_t nd = (dst->n + 63u) / 64u, ns = (src->n + 63u) / 64u;
    uint32_t n = nd < ns ? nd : ns;
    for (uint32_t i = 0; i < n; i++) dst->w[i] = src->w[i];
    for (uint32_t i = n; i < nd; i++) dst->w[i] = 0;
}

static inline bool bits_eq(const Bits *a, const Bits *b) {
    if (a->n != b->n) return false;
    uint32_t nw = (a->n + 63u) / 64u;
    for (uint32_t i = 0; i < nw; i++)
        if (a->w[i] != b->w[i]) return false;
    return true;
}

static inline uint32_t bits_count(const Bits *b) {
    uint32_t nw = (b->n + 63u) / 64u, c = 0;
    for (uint32_t i = 0; i < nw; i++) {
        uint64_t x = b->w[i];
        while (x) { x &= x - 1u; c++; }
    }
    return c;
}

static inline uint32_t bits_next(const Bits *b, uint32_t from) {
    if (from >= b->n) return b->n;
    uint32_t nw = (b->n + 63u) / 64u, wi = from >> 6;
    uint64_t x = b->w[wi] & (~(uint64_t)0 << (from & 63u));
    while (!x) {
        if (++wi >= nw) return b->n;
        x = b->w[wi];
    }
    uint32_t bit = wi * 64u + (uint32_t)__builtin_ctzll(x);
    return bit < b->n ? bit : b->n;
}

#endif /* SC_SIR_BITS_H */
