#ifndef SC_SAFEC_TRAP_H
#define SC_SAFEC_TRAP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Trap kinds named by the code the chelp_* emitters generate.  The numbers are
   part of the emitted C, so the enumerators and their order are fixed. */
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

/* A value handed to a trap: magnitude plus sign, so a 64-bit operand survives
   the trip without signed/unsigned conversion at every call site. */
typedef struct sc_val {
    uint64_t mag;
    int neg;
} sc_val;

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
    r.mag = r.neg ? (uint64_t)0 - (uint64_t)v : (uint64_t)v;
    return r;
}

#if defined(__GNUC__) || defined(__clang__)
#define SC_NORETURN __attribute__((noreturn))
#define SC_COLD_NORETURN __attribute__((noreturn, cold))
#define SC_UNLIKELY(x) __builtin_expect(!!(x), 0)
#define SC_UNREACHABLE() __builtin_unreachable()
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define SC_NORETURN _Noreturn
#define SC_COLD_NORETURN _Noreturn
#define SC_UNLIKELY(x) (x)
#define SC_UNREACHABLE() ((void)0)
#else
#define SC_NORETURN
#define SC_COLD_NORETURN
#define SC_UNLIKELY(x) (x)
#define SC_UNREACHABLE() ((void)0)
#endif

/* The three trap hooks the emitted helpers call.  Each reports and aborts. */
SC_COLD_NORETURN void sc_trap(const char *file, unsigned line, unsigned col, int kind);
SC_COLD_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,
                            const char *what, int nvals, sc_val a, sc_val b);
SC_COLD_NORETURN void sc_trap_bounds(const char *file, unsigned line, unsigned col,
                                sc_val idx, uint64_t len);

/* Runtime entry points (safec_rt.c). */
void sc_program_init(void);
void *sc_alloc(size_t n);
void sc_free(void *p);

#ifdef __cplusplus
}
#endif

#endif
