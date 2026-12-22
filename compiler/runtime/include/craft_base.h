#ifndef SC_CRAFT_BASE_H
#define SC_CRAFT_BASE_H

#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
#define SC_NORETURN __attribute__((noreturn))
#define SC_COLD_NORETURN __attribute__((noreturn, cold))
#define SC_ALWAYS_INLINE inline __attribute__((always_inline))
#define SC_UNLIKELY(x) __builtin_expect(!!(x), 0)
#define SC_UNREACHABLE() __builtin_unreachable()
#else
#define SC_NORETURN
#define SC_COLD_NORETURN
#define SC_ALWAYS_INLINE inline
#define SC_UNLIKELY(x) (x)
#define SC_UNREACHABLE() ((void)0)
#endif

#if defined(__GNUC__) || defined(__clang__)
#define SC_ALIGNOF(T) __alignof__(T)
#else
#define SC_ALIGNOF(T) offsetof(struct { char c; T t; }, t)
#endif

typedef union { long double ld; void *p; void (*fp)(void); uint64_t u; double d; } sc_max_align_t;

#if defined(__GNUC__) || defined(__clang__)
#define SC_INF_F64 (__builtin_inf())
#define SC_NAN_F64 (__builtin_nan(""))
#define SC_INF_F32 (__builtin_inff())
#define SC_NAN_F32 (__builtin_nanf(""))
#endif

typedef union { uint64_t u; double d; } sc_f64_bits;
typedef union { uint32_t u; float f; } sc_f32_bits;

#endif
