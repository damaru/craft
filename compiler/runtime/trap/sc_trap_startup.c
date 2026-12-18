#include "safec_trap.h"
#include "safec_platform.h"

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

SC_NORETURN void sc_trap_startup(const char *binding, const char *reason)
{
    uint8_t buf[8192];
    TrapWriter w;

    w.buf = buf;
    w.cap = sizeof buf;
    w.n = 0;
    tw_puts(&w, "startup: ");
    tw_puts(&w, binding ? binding : "");
    tw_puts(&w, " binding init failed: ");
    tw_puts(&w, reason ? reason : "");
    tw_putc(&w, (uint8_t)'\n');
    if (w.n < w.cap)
        w.buf[w.n] = '\0';
    sc_platform_trap(buf, w.n);
    sc_platform_abort();
}
