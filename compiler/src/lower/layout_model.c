#include "lower/layout.h"

/* prim[] index order is fixed by tcfg.h:
   0 i8, 1 i16, 2 i32, 3 i64, 4 ptr, 5 f32, 6 f64, 7 char, 8 bool,
   9 fnptr, 10 usize, 11 isize, 12 c_char, 13 c_short, 14 c_int,
   15 c_long, 16 c_longlong, 17 c_ssize. */
static const int prim_of[LP_COUNT] = {
    [LP_I8] = 0, [LP_I16] = 1, [LP_I32] = 2, [LP_I64] = 3,
    [LP_F32] = 5, [LP_F64] = 6, [LP_BOOL] = 8, [LP_CHAR] = 7,
    [LP_PTR] = 4, [LP_FNPTR] = 9, [LP_USIZE] = 10, [LP_ISIZE] = 11,
    [LP_C_CHAR] = 12, [LP_C_SHORT] = 13, [LP_C_INT] = 14,
    [LP_C_LONG] = 15, [LP_C_LLONG] = 16, [LP_C_SSIZE] = 17,
};

void layout_model_from(const TargetCfg *c, LayoutModel *out) {
    for (int i = 0; i < LP_COUNT; i++) {
        out->p[i].size = c->prim[prim_of[i]].size;
        out->p[i].align = c->prim[prim_of[i]].align;
    }
    out->c_char_signed = c->c_char_signed;
    out->has_c_ssize = c->has_c_ssize;
    out->max_align = c->max_align;
}

static void u64_str(char *b, uint64_t v) {
    char t[24];
    size_t n = 0;

    do {
        t[n++] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v != 0);
    for (size_t i = 0; i < n; i++)
        b[i] = t[n - 1 - i];
    b[n] = '\0';
}

typedef struct {
    CInt v[IK_COUNT];
    char lo[IK_COUNT][24], hi[IK_COUNT][24];
    LayoutModel src;
    bool live;
} CintTable;

static CintTable tab;

static void fill(CInt *ci, char *lo, char *hi, const char *ctype, int bits, bool sgn) {
    ci->ctype = ctype;
    ci->bits = bits;
    ci->is_signed = sgn;
    ci->wide = bits > 32 ? "uint64_t" : "uint32_t";
    ci->min_c = lo;
    ci->max_c = hi;
    if (bits <= 0) {
        lo[0] = '0'; lo[1] = '\0';
        hi[0] = '0'; hi[1] = '\0';
    } else if (sgn) {
        uint64_t lim = bits >= 64 ? (UINT64_C(1) << 63) : (UINT64_C(1) << (bits - 1));

        lo[0] = '-';
        u64_str(lo + 1, lim);
        u64_str(hi, lim - 1);
    } else {
        u64_str(lo, 0);
        u64_str(hi, bits >= 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1);
    }
}

static int bits_of(const LayoutModel *m, LayoutPrim p) {
    return (int)(m->p[p].size * 8u);
}

static void build(const LayoutModel *m) {
    int cb = bits_of(m, LP_C_CHAR);

    fill(&tab.v[IK_I8], tab.lo[IK_I8], tab.hi[IK_I8], "int8_t", 8, true);
    fill(&tab.v[IK_I16], tab.lo[IK_I16], tab.hi[IK_I16], "int16_t", 16, true);
    fill(&tab.v[IK_I32], tab.lo[IK_I32], tab.hi[IK_I32], "int32_t", 32, true);
    fill(&tab.v[IK_I64], tab.lo[IK_I64], tab.hi[IK_I64], "int64_t", 64, true);
    fill(&tab.v[IK_U8], tab.lo[IK_U8], tab.hi[IK_U8], "uint8_t", 8, false);
    fill(&tab.v[IK_U16], tab.lo[IK_U16], tab.hi[IK_U16], "uint16_t", 16, false);
    fill(&tab.v[IK_U32], tab.lo[IK_U32], tab.hi[IK_U32], "uint32_t", 32, false);
    fill(&tab.v[IK_U64], tab.lo[IK_U64], tab.hi[IK_U64], "uint64_t", 64, false);
    fill(&tab.v[IK_USIZE], tab.lo[IK_USIZE], tab.hi[IK_USIZE], "size_t", bits_of(m, LP_USIZE), false);
    fill(&tab.v[IK_ISIZE], tab.lo[IK_ISIZE], tab.hi[IK_ISIZE], "ptrdiff_t", bits_of(m, LP_ISIZE), true);
    fill(&tab.v[IK_CHAR], tab.lo[IK_CHAR], tab.hi[IK_CHAR], "uint32_t", 32, false);
    fill(&tab.v[IK_C_CHAR], tab.lo[IK_C_CHAR], tab.hi[IK_C_CHAR], "char", cb, m->c_char_signed);
    fill(&tab.v[IK_C_SCHAR], tab.lo[IK_C_SCHAR], tab.hi[IK_C_SCHAR], "signed char", cb, true);
    fill(&tab.v[IK_C_UCHAR], tab.lo[IK_C_UCHAR], tab.hi[IK_C_UCHAR], "unsigned char", cb, false);
    fill(&tab.v[IK_C_SHORT], tab.lo[IK_C_SHORT], tab.hi[IK_C_SHORT], "short", bits_of(m, LP_C_SHORT), true);
    fill(&tab.v[IK_C_USHORT], tab.lo[IK_C_USHORT], tab.hi[IK_C_USHORT], "unsigned short", bits_of(m, LP_C_SHORT), false);
    fill(&tab.v[IK_C_INT], tab.lo[IK_C_INT], tab.hi[IK_C_INT], "int", bits_of(m, LP_C_INT), true);
    fill(&tab.v[IK_C_UINT], tab.lo[IK_C_UINT], tab.hi[IK_C_UINT], "unsigned int", bits_of(m, LP_C_INT), false);
    fill(&tab.v[IK_C_LONG], tab.lo[IK_C_LONG], tab.hi[IK_C_LONG], "long", bits_of(m, LP_C_LONG), true);
    fill(&tab.v[IK_C_ULONG], tab.lo[IK_C_ULONG], tab.hi[IK_C_ULONG], "unsigned long", bits_of(m, LP_C_LONG), false);
    fill(&tab.v[IK_C_LLONG], tab.lo[IK_C_LLONG], tab.hi[IK_C_LLONG], "long long", bits_of(m, LP_C_LLONG), true);
    fill(&tab.v[IK_C_ULLONG], tab.lo[IK_C_ULLONG], tab.hi[IK_C_ULLONG], "unsigned long long", bits_of(m, LP_C_LLONG), false);
    fill(&tab.v[IK_C_SSIZE], tab.lo[IK_C_SSIZE], tab.hi[IK_C_SSIZE], "ssize_t", bits_of(m, LP_C_SSIZE), true);
}

static bool same_model(const LayoutModel *a, const LayoutModel *b) {
    for (int i = 0; i < LP_COUNT; i++) {
        if (a->p[i].size != b->p[i].size || a->p[i].align != b->p[i].align)
            return false;
    }
    return a->c_char_signed == b->c_char_signed && a->has_c_ssize == b->has_c_ssize &&
           a->max_align == b->max_align;
}

static void copy_model(LayoutModel *d, const LayoutModel *s) {
    for (int i = 0; i < LP_COUNT; i++) {
        d->p[i].size = s->p[i].size;
        d->p[i].align = s->p[i].align;
    }
    d->c_char_signed = s->c_char_signed;
    d->has_c_ssize = s->has_c_ssize;
    d->max_align = s->max_align;
}

/* The CInt structs and their min/max text are static storage: the accessor has
   no arena and callers hold the pointer.  The table is rebuilt when the model
   changes (the compiler uses one target model per process). */
const CInt *cint_get(const LayoutModel *m, IntKind k) {
    if (!m || (unsigned)k >= (unsigned)IK_COUNT)
        return NULL;
    if (!tab.live || !same_model(&tab.src, m)) {
        build(m);
        copy_model(&tab.src, m);
        tab.live = true;
    }
    if (k == IK_C_SSIZE && !m->has_c_ssize)
        return NULL;
    return &tab.v[k];
}
