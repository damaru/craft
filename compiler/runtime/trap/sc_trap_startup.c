#include "craft_trap.h"
#include "craft_platform.h"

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

SC_NORETURN void sc_trap_startup(const char *binding, const char *reason)
{
    uint8_t buf[8192];
    TrapWriter w;

    w.buf = buf;
    w.cap = sizeof buf;
    w.n = 0;
    tw_puts(&w, "startup: ");
    tw_putesc(&w, binding ? binding : "");
    tw_puts(&w, " binding init failed: ");
    tw_putesc(&w, reason ? reason : "");
    tw_putc(&w, (uint8_t)'\n');
    if (w.n < w.cap)
        w.buf[w.n] = '\0';
    sc_platform_trap(buf, w.n);
    sc_platform_abort();
}
