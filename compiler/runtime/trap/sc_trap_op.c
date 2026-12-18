#include "safec_trap.h"
#include "safec_platform.h"

#include "trapfmt.h"

extern const char *const sc_trap_kind_texts[];

static void append_bytes(char *dst, size_t cap, size_t *n, const uint8_t *src,
                         size_t sn)
{
    size_t i;

    for (i = 0; i < sn && *n + 1u < cap; i++)
        dst[(*n)++] = (char)src[i];
}

static void append_str(char *dst, size_t cap, size_t *n, const char *s)
{
    while (*s && *n + 1u < cap)
        dst[(*n)++] = *s++;
}

SC_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,
                            const char *what, int nvals, sc_val a, sc_val b)
{
    uint8_t buf[8192];
    uint8_t num[24];
    char text[1024];
    size_t tn = 0, n, nn;
    const char *base;

    base = (kind >= 1 && kind <= SC_TRAP_BOUNDS) ? sc_trap_kind_texts[kind] : "trap";
    if (what && what[0] != '\0')
        base = what;
    append_str(text, sizeof text, &tn, base);
    if (nvals >= 1) {
        append_str(text, sizeof text, &tn, ": ");
        nn = trapfmt_val(num, sizeof num, a.mag, a.neg);
        append_bytes(text, sizeof text, &tn, num, nn);
    }
    if (nvals >= 2) {
        append_str(text, sizeof text, &tn, ", ");
        nn = trapfmt_val(num, sizeof num, b.mag, b.neg);
        append_bytes(text, sizeof text, &tn, num, nn);
    }
    text[tn] = '\0';

    n = trapfmt_line(buf, sizeof buf, file, line, col, text, NULL, 0);
    sc_platform_trap(buf, n);
    sc_platform_abort();
}
