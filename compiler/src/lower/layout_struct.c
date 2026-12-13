#include "lower/layout.h"

static bool is_pow2(uint64_t v) {
    return v != 0 && (v & (v - 1)) == 0;
}

static bool add_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (a > UINT64_MAX - b)
        return false;
    *out = a + b;
    return true;
}

static bool round_up(uint64_t v, uint64_t a, uint64_t *out) {
    uint64_t r = v % a;

    if (r == 0) {
        *out = v;
        return true;
    }
    return add_u64(v, a - r, out);
}

/* C struct rule: fields in order, each at the next multiple of its alignment
   (unless packed), the size rounded up to the struct alignment.  trailing
   padding and the one-byte empty struct of Q68 are part of that rule. */
bool layout_struct(const LayoutModel *m, const SzAl *items, size_t n,
                   LayoutAttr at, Arena *a, Layout *out) {
    uint64_t align = 1, size = 0, *off = NULL;

    (void)m;
    if (at.align && !is_pow2(at.align))
        return false;

    if (n != 0) {
        if (n > SIZE_MAX / sizeof *off)
            return false;
        off = arena_alloc(a, n * sizeof *off);
        for (size_t i = 0; i < n; i++) {
            uint64_t fa = at.packed ? 1 : items[i].align;

            if (fa == 0)
                return false;
            if (!round_up(size, fa, &size))
                return false;
            off[i] = size;
            if (!add_u64(size, items[i].size, &size))
                return false;
            if (!at.packed && items[i].align > align)
                align = items[i].align;
        }
    } else {
        size = 1;                       /* Q68: empty struct has one byte */
    }

    if (at.align > align)
        align = at.align;
    if (!round_up(size, align, &size))
        return false;

    out->size = size;
    out->align = align;
    out->off = off;
    out->n = n;
    return true;
}

/* Every member starts at zero; the size is the largest member size rounded
   up to the largest member alignment. */
bool layout_union(const LayoutModel *m, const SzAl *items, size_t n, Layout *out) {
    uint64_t align = 1, size = 1;

    (void)m;
    for (size_t i = 0; i < n; i++) {
        if (items[i].align == 0)
            return false;
        if (items[i].size > size)
            size = items[i].size;
        if (items[i].align > align)
            align = items[i].align;
    }
    if (!round_up(size, align, &size))
        return false;

    out->size = size;
    out->align = align;
    out->off = NULL;
    out->n = n;
    return true;
}

/* n == 0 gives the one-byte placeholder of [0]T (Q68). */
bool layout_array(const SzAl *elem, uint64_t n, SzAl *out) {
    uint64_t size;

    if (elem == NULL || elem->size == 0 || elem->align == 0)
        return false;
    if (n == 0) {
        out->size = 1;
        out->align = 1;
        return true;
    }
    if (n > UINT64_MAX / elem->size)
        return false;
    size = elem->size * n;
    if (!round_up(size, elem->align, &size))
        return false;
    /* SzAl holds uint32_t: refuse a size the model cannot represent instead
       of narrowing the 64-bit product into it (3.4f).  layout_vec has always
       done this through mul_u32. */
    if (size > UINT32_MAX)
        return false;

    out->size = (uint32_t)size;
    out->align = elem->align;
    return true;
}
