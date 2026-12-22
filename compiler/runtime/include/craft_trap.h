#ifndef SC_CRAFT_TRAP_H
#define SC_CRAFT_TRAP_H

#include "craft_base.h"

typedef enum {
    SC_TRAP_DIV_ZERO = 1,
    SC_TRAP_DIV_OVERFLOW,
    SC_TRAP_REM_ZERO,
    SC_TRAP_REM_OVERFLOW,
    SC_TRAP_SHIFT,
    SC_TRAP_FLOAT_CONV,
    SC_TRAP_INT_CONV,
    SC_TRAP_REQUIRES,
    SC_TRAP_KEY_ABSENT,
    SC_TRAP_DROP,
    SC_TRAP_ALLOC,
    SC_TRAP_UNREACHABLE,
    SC_TRAP_OVERFLOW,
    SC_TRAP_BOUNDS
} sc_trap_kind;

typedef struct { uint64_t mag; int neg; } sc_val;

static inline sc_val sc_val_u(uint64_t v)
{
    sc_val r;

    r.mag = v;
    r.neg = 0;
    return r;
}

static inline sc_val sc_val_s(int64_t v)
{
    sc_val r;

    r.neg = v < 0;
    r.mag = r.neg ? 0 - (uint64_t)v : (uint64_t)v;
    return r;
}

SC_COLD_NORETURN void sc_trap(const char *file, unsigned line, unsigned col, int kind);
SC_COLD_NORETURN void sc_trap_bounds(const char *file, unsigned line, unsigned col, sc_val idx, uint64_t len);
SC_COLD_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind, const char *what,
                            int nvals, sc_val a, sc_val b);
SC_COLD_NORETURN void sc_trap_explicit(const char *file, unsigned line, unsigned col, const uint8_t *msg, size_t len);
SC_COLD_NORETURN void sc_trap_startup(const char *binding, const char *reason);
SC_COLD_NORETURN void sc_trap_stub(const char *family, const char *fn);
SC_COLD_NORETURN void sc_trap_deadlock(const char *what);

#define sc_trap_unreachable(f, l, c) sc_trap((f), (l), (c), SC_TRAP_UNREACHABLE)

#endif
