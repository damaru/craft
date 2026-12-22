#include "craft_trap.h"
#include "craft_platform.h"

#include "trapfmt.h"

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

SC_NORETURN void sc_trap_bounds(const char *file, unsigned line, unsigned col,
                                sc_val idx, uint64_t len)
{
    uint8_t buf[8192];
    uint8_t num[24];
    char text[128];
    size_t tn = 0, n, nn;

    append_str(text, sizeof text, &tn, "index ");
    nn = trapfmt_val(num, sizeof num, idx.mag, idx.neg);
    append_bytes(text, sizeof text, &tn, num, nn);
    append_str(text, sizeof text, &tn, " out of range for length ");
    nn = trapfmt_u64(num, sizeof num, len);
    append_bytes(text, sizeof text, &tn, num, nn);
    text[tn] = '\0';

    n = trapfmt_line(buf, sizeof buf, file, line, col, text, NULL, 0);
    sc_platform_trap(buf, n);
    sc_platform_abort();
}
