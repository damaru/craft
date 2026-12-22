#include "craft_bounds.h"

#include <stdint.h>

#include "craft_trap.h"

size_t sc_index_check(size_t idx, size_t len, const char *file, unsigned line,
                      unsigned col)
{
    if (SC_UNLIKELY(idx >= len)) {
        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)idx), (uint64_t)len);
        SC_UNREACHABLE();
    }
    return idx;
}

void sc_slice_check(size_t lo, size_t hi, size_t step, size_t len,
                    const char *file, unsigned line, unsigned col)
{
    if (SC_UNLIKELY(step == 0)) {
        sc_trap_op(file, line, col, SC_TRAP_BOUNDS, "slice step is zero", 0,
                   sc_val_u(0), sc_val_u(0));
        SC_UNREACHABLE();
    }
    if (SC_UNLIKELY(lo > hi)) {
        sc_trap_op(file, line, col, SC_TRAP_BOUNDS,
                   "slice range start is after its end", 0, sc_val_u(0), sc_val_u(0));
        SC_UNREACHABLE();
    }
    if (SC_UNLIKELY(hi > len)) {
        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)hi), (uint64_t)len);
        SC_UNREACHABLE();
    }
}
