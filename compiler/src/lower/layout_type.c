#include "lower/layout.h"

static const LayoutPrim prim_of[P_COUNT] = {
    [P_I8] = LP_I8, [P_I16] = LP_I16, [P_I32] = LP_I32, [P_I64] = LP_I64,
    [P_U8] = LP_I8, [P_U16] = LP_I16, [P_U32] = LP_I32, [P_U64] = LP_I64,
    [P_ISIZE] = LP_ISIZE, [P_USIZE] = LP_USIZE,
    [P_C_CHAR] = LP_C_CHAR, [P_C_SCHAR] = LP_C_CHAR, [P_C_UCHAR] = LP_C_CHAR,
    [P_C_SHORT] = LP_C_SHORT, [P_C_USHORT] = LP_C_SHORT,
    [P_C_INT] = LP_C_INT, [P_C_UINT] = LP_C_INT,
    [P_C_LONG] = LP_C_LONG, [P_C_ULONG] = LP_C_LONG,
    [P_C_LLONG] = LP_C_LLONG, [P_C_ULLONG] = LP_C_LLONG,
    [P_C_SSIZE] = LP_C_SSIZE,
    [P_F32] = LP_F32, [P_F64] = LP_F64,
    [P_BOOL] = LP_BOOL, [P_CHAR] = LP_CHAR,
};

static bool sz_of(const LayoutModel *m, LayoutPrim p, SzAl *out) {
    if ((unsigned)p >= LP_COUNT)
        return false;
    *out = m->p[p];
    return out->size != 0 && out->align != 0;
}

static bool type_sz(const LayoutModel *m, const LayoutTypeOps *ops,
                    const void *ty, Arena *a, SzAl *out) {
    Layout l;

    if (!layout_type(m, ops, ty, a, &l))
        return false;
    if (l.size > UINT32_MAX || l.align > UINT32_MAX)
        return false;
    out->size = (uint32_t)l.size;
    out->align = (uint32_t)l.align;
    return true;
}

static bool fields_sz(const LayoutModel *m, const LayoutTypeOps *ops,
                      const void *ty, Arena *a, SzAl **out, size_t *n) {
    uint32_t k = ops->nfields ? ops->nfields(ops->cx, ty) : 0;
    SzAl *it = NULL;

    *out = NULL;
    *n = 0;
    if (k == 0)
        return true;
    if ((size_t)k * sizeof *it / sizeof *it != k)
        return false;
    it = arena_alloc(a, (size_t)k * sizeof *it);
    for (uint32_t i = 0; i < k; i++) {
        const void *f = ops->field ? ops->field(ops->cx, ty, i) : NULL;

        if (f == NULL || !type_sz(m, ops, f, a, &it[i]))
            return false;
    }
    *out = it;
    *n = k;
    return true;
}

static bool round_up(uint64_t v, uint64_t a, uint64_t *out) {
    uint64_t r;

    if (a == 0)
        return false;
    r = v % a;
    if (r == 0) {
        *out = v;
        return true;
    }
    if (v > UINT64_MAX - (a - r))
        return false;
    *out = v + (a - r);
    return true;
}

/* `pragma(packed)` and `pragma(align(N))` on an aggregate change what the
   emitted C lays out: emit_type.c writes `__attribute__((packed))` and
   `__attribute__((aligned(N)))` on the record, union or struct alike. A
   struct's rule lives in layout_struct; a union's did not look at the pragmas
   at all, so `pragma(align(16))` on a union of an i32 and an f64 was modelled
   as 8/8 while the C compiler measured 16/16 and rejected the layout
   assertion. Apply the same attribute here: packing drops the alignment to
   the byte, an explicit alignment raises it, and the size rounds up to it. */
static bool union_attr(LayoutAttr at, Layout *out) {
    uint64_t align = out->align, size;

    if (at.align && (at.align & (at.align - 1)) != 0)
        return false;                   /* not a power of two */
    if (at.packed)
        align = 1;
    if (at.align > align)
        align = at.align;
    if (align == 0 || !round_up(out->size, align, &size))
        return false;
    out->size = size;
    out->align = align;
    return true;
}

static bool layout_aggr(const LayoutModel *m, const LayoutTypeOps *ops,
                        const void *ty, Arena *a, bool is_union, Layout *out) {
    SzAl *it;
    size_t n;
    LayoutAttr at = { false, 0 };
    uint32_t prag = ops->pragmas ? ops->pragmas(ops->cx, ty) : 0;

    if (!fields_sz(m, ops, ty, a, &it, &n))
        return false;
    at.packed = (prag & LP_PACKED) != 0;
    if (prag & LP_ALIGN) {
        uint64_t req = ops->align_req ? ops->align_req(ops->cx, ty) : 0;

        if (req > UINT32_MAX)
            return false;
        at.align = (uint32_t)req;
    }
    if (is_union)
        return layout_union(m, it, n, out) && union_attr(at, out);
    return layout_struct(m, it, n, at, a, out);
}

static bool layout_enum_ty(const LayoutModel *m, const LayoutTypeOps *ops,
                           const void *ty, Arena *a, Layout *out) {
    uint32_t k = ops->nvariants ? ops->nvariants(ops->cx, ty) : 0;
    Layout *pl = NULL;
    SzAl tag, *ptag = NULL;
    bool any_payload = false;
    PrimKind up = ops->prim ? ops->prim(ops->cx, ty) : P_VOID;

    /* Q200: an enum declared `: T` has T as its tag type (a plain enum is
       laid out as T itself; a payload enum as `{ T tag; union u; }`). The
       adapter answers the underlying primitive through `prim`; P_VOID means
       there is no written `: T` and discriminants fit C `int`. */
    if (up != P_VOID) {
        if ((unsigned)up >= P_COUNT || !sz_of(m, prim_of[up], &tag))
            return false;
        ptag = &tag;
    }
    if (k != 0) {
        if ((size_t)k * sizeof *pl / sizeof *pl != k)
            return false;
        pl = arena_alloc(a, (size_t)k * sizeof *pl);
        for (uint32_t v = 0; v < k; v++) {
            const void *p = ops->variant_payload ? ops->variant_payload(ops->cx, ty, v) : NULL;

            if (p == NULL) {
                pl[v].size = 0;
                pl[v].align = 1;
                pl[v].off = NULL;
                pl[v].n = 0;
            } else if (!layout_type(m, ops, p, a, &pl[v])) {
                return false;
            } else if (pl[v].size != 0) {
                any_payload = true;
            }
        }
    }
    /* A plain payloadless enum without `: T` (whose discriminants fit C `int`)
       is emitted as `typedef enum E {... } E;`, which C lays out as `int`.
       Payload enums without `: T` keep Q50's by-count tag (`u8`/`u16`/`u32`). */
    if (ptag == NULL && !any_payload) {
        if (!sz_of(m, LP_C_INT, &tag))
            return false;
        ptag = &tag;
    }
    return layout_enum(m, k, ptag, pl, a, out);
}

static bool layout_pair(const LayoutModel *m, LayoutPrim x, LayoutPrim y,
                        Arena *a, Layout *out) {
    SzAl it[2];
    LayoutAttr at = { false, 0 };

    if (!sz_of(m, x, &it[0]) || !sz_of(m, y, &it[1]))
        return false;
    return layout_struct(m, it, 2, at, a, out);
}

bool layout_type(const LayoutModel *m, const LayoutTypeOps *ops,
                 const void *ty, Arena *a, Layout *out) {
    LayoutKind k;

    if (m == NULL || ops == NULL || ops->kind == NULL || ty == NULL || out == NULL)
        return false;
    if (ops->atomic_value && ops->atomic_value(ops->cx, ty)) {
        /* One sc_atomicN_t member, whose union includes sc_max_align_t, so
           its size and alignment are the target's max alignment. */
        if (m->max_align == 0)
            return false;
        out->size = m->max_align;
        out->align = m->max_align;
        out->n = 1;
        out->off = arena_alloc(a, sizeof *out->off);
        out->off[0] = 0;
        return true;
    }
    k = ops->kind(ops->cx, ty);
    switch (k) {
    case LK_VOID:
        out->size = 0;
        out->align = 1;
        out->off = NULL;
        out->n = 0;
        return true;
    case LK_PRIM: {
        PrimKind p = ops->prim ? ops->prim(ops->cx, ty) : P_VOID;

        if ((unsigned)p >= P_COUNT)
            return false;
        if (p == P_VOID) {
            out->size = 0;
            out->align = 1;
            out->off = NULL;
            out->n = 0;
            return true;
        }
        if (m->p[prim_of[p]].size == 0 || m->p[prim_of[p]].align == 0)
            return false;
        out->size = m->p[prim_of[p]].size;
        out->align = m->p[prim_of[p]].align;
        out->off = NULL;
        out->n = 0;
        return true;
    }
    case LK_PTR:
    case LK_FNPTR: {
        SzAl s;

        if (!sz_of(m, k == LK_PTR ? LP_PTR : LP_FNPTR, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        out->off = NULL;
        out->n = 0;
        return true;
    }
    case LK_ARRAY: {
        const void *elem = ops->elem ? ops->elem(ops->cx, ty) : NULL;
        uint64_t n;
        SzAl es, s;

        if (elem == NULL || ops->array_len == NULL ||
            !ops->array_len(ops->cx, ty, &n))
            return false;
        if (!type_sz(m, ops, elem, a, &es) || !layout_array(&es, n, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        out->off = NULL;
        out->n = 0;
        return true;
    }
    case LK_STRUCT:
        return layout_aggr(m, ops, ty, a, false, out);
    case LK_UNION:
        return layout_aggr(m, ops, ty, a, true, out);
    case LK_ENUM:
        return layout_enum_ty(m, ops, ty, a, out);
    case LK_TUPLE: {
        SzAl *it;
        size_t n;
        LayoutAttr at = { false, 0 };

        if (!fields_sz(m, ops, ty, a, &it, &n))
            return false;
        return layout_struct(m, it, n, at, a, out);
    }
    case LK_SLICE:
    case LK_STR:
        return layout_pair(m, LP_PTR, LP_USIZE, a, out);
    case LK_CLOSURE:
        /* Stack/borrowed closures (`ref`/`mut`) are { fn_ptr, env_ptr };
           owned/GC closures (`own`/`gc`) are { fn_ptr, env_ptr, drop_fn }. */
        if (ops->closure_owned && ops->closure_owned(ops->cx, ty)) {
            SzAl it[3];
            LayoutAttr at = { false, 0 };

            if (!sz_of(m, LP_PTR, &it[0]))
                return false;
            it[1] = it[0];
            it[2] = it[0];
            return layout_struct(m, it, 3, at, a, out);
        }
        return layout_pair(m, LP_PTR, LP_PTR, a, out);
    case LK_DYN:
        return layout_pair(m, LP_PTR, LP_PTR, a, out);
    case LK_VEC: {
        const void *elem = ops->elem ? ops->elem(ops->cx, ty) : NULL;
        uint64_t n;
        SzAl lane, s;

        if (elem == NULL || ops->array_len == NULL ||
            !ops->array_len(ops->cx, ty, &n) || n == 0 || n > UINT32_MAX)
            return false;
        if (!type_sz(m, ops, elem, a, &lane) ||
            !layout_vec(&lane, (uint32_t)n, false, 0, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        out->off = NULL;
        out->n = 0;
        return true;
    }
    case LK_MASK: {
        uint64_t n;
        SzAl s;

        if (ops->array_len == NULL || !ops->array_len(ops->cx, ty, &n) ||
            n == 0 || n > UINT32_MAX || !layout_mask((uint32_t)n, &s))
            return false;
        out->size = s.size;
        out->align = s.align;
        out->off = NULL;
        out->n = 0;
        return true;
    }
    case LK_OPAQUE:
        return false;
    }
    return false;
}
