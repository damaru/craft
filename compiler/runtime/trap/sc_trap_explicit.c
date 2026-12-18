#include "safec_trap.h"
#include "safec_platform.h"

#include "trapfmt.h"

SC_NORETURN void sc_trap_explicit(const char *file, unsigned line, unsigned col,
                                  const uint8_t *msg, size_t len)
{
    uint8_t buf[8192];
    size_t n;

    if (!msg) {
        msg = (const uint8_t *)"";
        len = 0;
    }
    n = trapfmt_line(buf, sizeof buf, file, line, col, "explicit", msg, len);
    sc_platform_trap(buf, n);
    sc_platform_abort();
}
