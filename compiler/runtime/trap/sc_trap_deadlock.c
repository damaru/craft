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

SC_NORETURN void sc_trap_deadlock(const char *what)
{
    uint8_t buf[8192];
    TrapWriter w;

    w.buf = buf;
    w.cap = sizeof buf;
    w.n = 0;
    tw_puts(&w, "deadlock: ");
    tw_putesc(&w, what ? what : "");
    tw_puts(&w, " would block forever (single thread binding)\n");
    if (w.n < w.cap)
        w.buf[w.n] = '\0';
    sc_platform_trap(buf, w.n);
    sc_platform_abort();
}
