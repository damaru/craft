#include "j.h"

#include <string.h>

/* Independent C99 integer semantics (spec/language.md §4.1, §7.1). */

static uint64_t jmask(unsigned bits) {
    if (bits == 0) return 0;
    if (bits >= 64) return ~UINT64_C(0);
    return (UINT64_C(1) << bits) - 1;
}

static int64_t jsext(uint64_t v, unsigned bits) {
    uint64_t m = jmask(bits);
    uint64_t x = v & m;
    if (bits > 0 && bits < 64 && (x & (UINT64_C(1) << (bits - 1))))
        x |= ~m;
    return (int64_t)x;
}

bool j_ty_int(const JSx *ty, unsigned *bits, bool *sgn) {
    if (!ty || ty->kind != JSX_ATOM || !ty->text)
        return false;
    if (strcmp(ty->text, "u8") == 0)  { *bits = 8;  *sgn = false; return true; }
    if (strcmp(ty->text, "u16") == 0) { *bits = 16; *sgn = false; return true; }
    if (strcmp(ty->text, "u32") == 0) { *bits = 32; *sgn = false; return true; }
    if (strcmp(ty->text, "u64") == 0) { *bits = 64; *sgn = false; return true; }
    if (strcmp(ty->text, "i8") == 0)  { *bits = 8;  *sgn = true;  return true; }
    if (strcmp(ty->text, "i16") == 0) { *bits = 16; *sgn = true;  return true; }
    if (strcmp(ty->text, "i32") == 0) { *bits = 32; *sgn = true;  return true; }
    if (strcmp(ty->text, "i64") == 0) { *bits = 64; *sgn = true;  return true; }
    return false;
}

bool j_int_un(const char *op, unsigned bits, bool sgn, uint64_t a, uint64_t *out) {
    uint64_t m = jmask(bits);
    uint64_t x = a & m;
    (void)sgn;
    if (strcmp(op, "neg") == 0)  { *out = (UINT64_C(0) - x) & m; return true; }
    if (strcmp(op, "bnot") == 0) { *out = (~x) & m; return true; }
    if (strcmp(op, "not") == 0)  { *out = (x == 0) ? 1 : 0; return true; }
    return false;
}

bool j_int_bin(const char *op, unsigned bits, bool sgn, uint64_t a, uint64_t b, uint64_t *out) {
    uint64_t m = jmask(bits);
    uint64_t ua = a & m;
    uint64_t ub = b & m;

    if (strcmp(op, "add") == 0)  { *out = (ua + ub) & m; return true; }
    if (strcmp(op, "sub") == 0)  { *out = (ua - ub) & m; return true; }
    if (strcmp(op, "mul") == 0)  { *out = (ua * ub) & m; return true; }
    if (strcmp(op, "band") == 0) { *out = (ua & ub) & m; return true; }
    if (strcmp(op, "bor") == 0)  { *out = (ua | ub) & m; return true; }
    if (strcmp(op, "bxor") == 0) { *out = (ua ^ ub) & m; return true; }
    if (strcmp(op, "eq") == 0)   { *out = (ua == ub) ? 1 : 0; return true; }
    if (strcmp(op, "ne") == 0)   { *out = (ua != ub) ? 1 : 0; return true; }
    if (strcmp(op, "div") == 0) {
        if (ub == 0) return false;
        if (!sgn) { *out = (ua / ub) & m; return true; }
        if (ua == (UINT64_C(1) << (bits - 1)) && jsext(ub, bits) == -1) return false;
        *out = ((uint64_t)(jsext(ua, bits) / jsext(ub, bits))) & m;
        return true;
    }
    if (strcmp(op, "rem") == 0) {
        if (ub == 0) return false;
        if (!sgn) { *out = (ua % ub) & m; return true; }
        if (ua == (UINT64_C(1) << (bits - 1)) && jsext(ub, bits) == -1) return false;
        *out = ((uint64_t)(jsext(ua, bits) % jsext(ub, bits))) & m;
        return true;
    }
    if (strcmp(op, "shl") == 0) {
        if (b >= bits) return false;
        *out = (ua << (unsigned)b) & m;
        return true;
    }
    if (strcmp(op, "shr") == 0) {
        if (b >= bits) return false;
        if (!sgn) {
            *out = (ua >> (unsigned)b) & m;
        } else {
            unsigned sh = (unsigned)b;
            uint64_t r = ua >> sh;
            if ((ua & (UINT64_C(1) << (bits - 1))) && sh > 0)
                r |= (m ^ (m >> sh));
            *out = r & m;
        }
        return true;
    }
    {
        int cmp = !sgn ? (ua < ub ? -1 : ua > ub ? 1 : 0)
                       : (jsext(ua, bits) < jsext(ub, bits) ? -1 : jsext(ua, bits) > jsext(ub, bits) ? 1 : 0);
        if (strcmp(op, "lt") == 0) { *out = cmp < 0 ? 1 : 0; return true; }
        if (strcmp(op, "le") == 0) { *out = cmp <= 0 ? 1 : 0; return true; }
        if (strcmp(op, "gt") == 0) { *out = cmp > 0 ? 1 : 0; return true; }
        if (strcmp(op, "ge") == 0) { *out = cmp >= 0 ? 1 : 0; return true; }
    }
    return false;
}
