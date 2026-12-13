#include "lower/layout.h"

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

/* Q50: a discriminant fits u8 for up to 256 variants, u16 up to 65536,
   u32 above that; there is no tag wider than u32.  The tag alignment is the
   model's alignment of that unsigned type (unsigned shares the signed
   entry of the model). */
static bool tag_by_count(const LayoutModel *m, size_t n, SzAl *out) {
    LayoutPrim p;

    if (n <= 256) {
        p = LP_I8;
    } else if (n <= 65536) {
        p = LP_I16;
    } else if ((uint64_t)n <= (uint64_t)UINT32_MAX + 1) {
        p = LP_I32;
    } else {
        return false;
    }
    *out = m->p[p];
    return out->size != 0 && out->align != 0;
}

/* Q50/Q200: the tag (by count or the caller's underlying type), then the
   union of the variant payloads, laid out by the C struct rule.  A payload
   member is one variant's payload struct; all of them start at the same
   offset because they overlap in the union.  Zero-sized payloads (void,
   Q126) add no union member, so a payloadless enum is just its tag.
   out->off is the field-offset array of that struct: off[0] the tag (0)
   and, when a payload member exists, off[1] its offset. */
bool layout_enum(const LayoutModel *m, size_t nvariants, const SzAl *tag,
                 const Layout *payload, Arena *a, Layout *out) {
    SzAl tg, pl = { 0, 1 };
    SzAl items[2];
    uint64_t psize = 0, palign = 1;
    size_t npl = 0;

    if (m == NULL || out == NULL)
        return false;
    if (nvariants != 0 && payload == NULL)
        return false;

    if (tag != NULL) {
        if (tag->size == 0 || tag->align == 0)
            return false;
        tg = *tag;
    } else if (!tag_by_count(m, nvariants, &tg)) {
        return false;
    }

    for (size_t i = 0; i < nvariants; i++) {
        if (payload[i].size == 0)
            continue;
        if (payload[i].align == 0)
            return false;
        if (payload[i].size > psize)
            psize = payload[i].size;
        if (payload[i].align > palign)
            palign = payload[i].align;
        npl++;
    }
    if (npl != 0) {
        /* Round first, then check: the review's 3.4f is that the guard used to
           run before round_up, so a psize just under UINT32_MAX could round
           over and be narrowed by the cast below. */
        if (!round_up(psize, palign, &psize))
            return false;
        if (psize > UINT32_MAX || palign > UINT32_MAX)
            return false;
        pl.size = (uint32_t)psize;
        pl.align = (uint32_t)palign;
    }

    items[0] = tg;
    items[1] = pl;
    return layout_struct(m, items, npl != 0 ? 2 : 1, (LayoutAttr){ false, 0 }, a, out);
}
