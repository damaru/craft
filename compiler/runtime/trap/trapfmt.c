#include "trapfmt.h"

typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t n;
} TrapWriter;

static void tw_putc(TrapWriter *w, uint8_t c)
{
    if (w->n < w->cap)
        w->buf[w->n++] = c;
}

static void tw_puts(TrapWriter *w, const char *s)
{
    if (!s)
        return;
    while (*s)
        tw_putc(w, (uint8_t)*s++);
}

static void tw_putmem(TrapWriter *w, const uint8_t *p, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
        tw_putc(w, p[i]);
}

static int is_control(uint8_t c)
{
    return c < 0x20u || c == 0x7fu;
}

static uint8_t hex_digit(unsigned v)
{
    static const uint8_t digits[] = "0123456789abcdef";

    return digits[v & 0x0fu];
}

size_t trapfmt_esc(uint8_t *dst, size_t cap, const uint8_t *src, size_t n)
{
    size_t o = 0, i, k, limit;

    if (!src)
        n = 0;
    limit = n < 1024u ? n : 1024u;
    for (i = 0; i < limit; i++) {
        uint8_t c = src[i];

        if (is_control(c)) {
            uint8_t out[4];

            out[0] = (uint8_t)'\\';
            out[1] = (uint8_t)'x';
            out[2] = hex_digit(c >> 4);
            out[3] = hex_digit(c);
            for (k = 0; k < 4u; k++) {
                if (o < cap)
                    dst[o++] = out[k];
            }
        } else if (o < cap) {
            dst[o++] = c;
        }
    }
    if (n > 1024u) {
        static const char dots[] = "...";

        for (k = 0; k < 3u; k++) {
            if (o < cap)
                dst[o++] = (uint8_t)dots[k];
        }
    }
    return o;
}

size_t trapfmt_esc_str(uint8_t *dst, size_t cap, const char *s)
{
    size_t n = 0;

    if (!s)
        return 0;
    while (s[n] != '\0')
        n++;
    return trapfmt_esc(dst, cap, (const uint8_t *)s, n);
}

size_t trapfmt_u64(uint8_t *buf, size_t cap, uint64_t v)
{
    uint8_t tmp[24];
    size_t n = 0, i;

    do {
        tmp[n++] = (uint8_t)('0' + (unsigned)(v % 10u));
        v /= 10u;
    } while (v != 0u);

    for (i = 0; i < n && i < cap; i++)
        buf[i] = tmp[n - 1u - i];
    if (cap > n)
        buf[n] = '\0';
    return n < cap ? n : cap;
}

size_t trapfmt_val(uint8_t *buf, size_t cap, uint64_t mag, int neg)
{
    size_t n = 0;
    uint8_t digits[24];
    size_t dn = 0, i;

    if (cap == 0)
        return 0;
    if (neg) {
        buf[n++] = (uint8_t)'-';
        if (n == cap)
            return n;
    }
    do {
        digits[dn++] = (uint8_t)('0' + (unsigned)(mag % 10u));
        mag /= 10u;
    } while (mag != 0u);
    for (i = 0; i < dn && n < cap; i++)
        buf[n++] = digits[dn - 1u - i];
    if (cap > n)
        buf[n] = '\0';
    return n;
}

size_t trapfmt_line(uint8_t *buf, size_t cap, const char *file, unsigned line,
                    unsigned col, const char *text, const uint8_t *msg, size_t msglen)
{
    TrapWriter w;
    uint8_t num[24];
    size_t n;

    w.buf = buf;
    w.cap = cap;
    w.n = 0;
    tw_puts(&w, file ? file : "<unknown>");
    tw_putc(&w, (uint8_t)':');
    n = trapfmt_u64(num, sizeof num, (uint64_t)line);
    tw_putmem(&w, num, n);
    tw_putc(&w, (uint8_t)':');
    n = trapfmt_u64(num, sizeof num, (uint64_t)col);
    tw_putmem(&w, num, n);
    tw_puts(&w, ": trap: ");
    tw_puts(&w, text ? text : "");
    if (msg != NULL) {
        tw_puts(&w, ": ");
        w.n += trapfmt_esc(w.buf + w.n, w.cap - w.n, msg, msglen);
    }
    tw_putc(&w, (uint8_t)'\n');
    if (w.n < w.cap)
        w.buf[w.n] = '\0';
    return w.n;
}
