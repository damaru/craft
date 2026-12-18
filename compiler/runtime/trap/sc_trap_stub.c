#include "safec_trap.h"
#include "safec_platform.h"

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

static void tw_putesc(TrapWriter *w, const char *s)
{
    w->n += trapfmt_esc_str(w->buf + w->n, w->cap - w->n, s);
}

SC_NORETURN void sc_trap_stub(const char *family, const char *fn)
{
    uint8_t buf[8192];
    TrapWriter w;

    w.buf = buf;
    w.cap = sizeof buf;
    w.n = 0;
    tw_putesc(&w, fn ? fn : "");
    tw_puts(&w, ": trap: binding not selected: ");
    tw_putesc(&w, family ? family : "");
    tw_putc(&w, (uint8_t)'\n');
    if (w.n < w.cap)
        w.buf[w.n] = '\0';
    sc_platform_trap(buf, w.n);
    sc_platform_abort();
}
