#include "safec_trap.h"
#include "safec_platform.h"

#include "trapfmt.h"

const char *const sc_trap_kind_texts[] = {
    NULL,
    "division by zero",
    "division overflow (MIN / -1)",
    "remainder by zero",
    "remainder overflow (MIN % -1)",
    "shift count out of range",
    "float to integer conversion out of range or NaN",
    "integer conversion out of range",
    "requires failed",
    "key not found",
    "trap in drop",
    "allocation failed",
    "unreachable",
    "integer overflow",
    "index out of range"
};

SC_NORETURN void sc_trap(const char *file, unsigned line, unsigned col, int kind)
{
    uint8_t buf[8192];
    const char *text;
    size_t n;

    text = (kind >= 1 && kind <= SC_TRAP_BOUNDS) ? sc_trap_kind_texts[kind] : "trap";
    n = trapfmt_line(buf, sizeof buf, file, line, col, text, NULL, 0);
    sc_platform_trap(buf, n);
    sc_platform_abort();
}
