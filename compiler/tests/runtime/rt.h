#ifndef SC_RT_H
#define SC_RT_H

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* C99 check macros shared by runtime tests.  Every test is a plain main that
   ends with TEST_MAIN_END(). */
static int rt_fails;

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        rt_fails++; \
    } \
} while (0)

#define CHECK_EQ_STR(a, b) do { \
    const char *sc_a_ = (a), *sc_b_ = (b); \
    if (strcmp(sc_a_, sc_b_) != 0) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s == %s (\"%s\" != \"%s\")\n", \
                __FILE__, __LINE__, #a, #b, sc_a_, sc_b_); \
        rt_fails++; \
    } \
} while (0)

#define CHECK_EQ_INT(a, b) do { \
    long long sc_a_ = (long long)(a), sc_b_ = (long long)(b); \
    if (sc_a_ != sc_b_) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s == %s (%lld != %lld)\n", \
                __FILE__, __LINE__, #a, #b, sc_a_, sc_b_); \
        rt_fails++; \
    } \
} while (0)

#define CHECK_EQ_U64(a, b) do { \
    unsigned long long sc_a_ = (unsigned long long)(a), sc_b_ = (unsigned long long)(b); \
    if (sc_a_ != sc_b_) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s == %s (%llu != %llu)\n", \
                __FILE__, __LINE__, #a, #b, sc_a_, sc_b_); \
        rt_fails++; \
    } \
} while (0)

#define CHECK_EQ_MEM(a, b, n) do { \
    const unsigned char *rt_ma_ = (const unsigned char *)(a); \
    const unsigned char *rt_mb_ = (const unsigned char *)(b); \
    size_t rt_mn_ = (size_t)(n); \
    if (rt_mn_ != 0 && memcmp(rt_ma_, rt_mb_, rt_mn_) != 0) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s == %s (%lu bytes differ)\n", \
                __FILE__, __LINE__, #a, #b, (unsigned long)rt_mn_); \
        rt_fails++; \
    } \
} while (0)

#define TEST_MAIN_END() return rt_fails ? 1 : 0

/* Trap capture (spec/bindings.md §6, spec/language.md §14.4).
   Including this header defines sc_platform_trap and sc_platform_abort so a
   trap call returns through longjmp(rt_trap_jmp, 1) instead of aborting the
   test process.  Define RT_NO_TRAP_CAPTURE before including this header to
   omit the hooks (for a test that runs the hosted platform archive). */
#ifndef RT_NO_TRAP_CAPTURE

#define RT_TRAP_BUF_SIZE 8192

static jmp_buf rt_trap_jmp;
static unsigned char rt_trap_msg[RT_TRAP_BUF_SIZE];
static size_t rt_trap_len;
static int rt_trap_caught;

#define RT_TRAP_RESET() do { \
    rt_trap_len = 0; \
    rt_trap_caught = 0; \
    rt_trap_msg[0] = '\0'; \
} while (0)

#if defined(__GNUC__) || defined(__clang__)
#define RT_NORETURN __attribute__((noreturn))
#else
#define RT_NORETURN
#endif

void sc_platform_trap(const uint8_t *msg, size_t len)
{
    size_t n = len < RT_TRAP_BUF_SIZE - 1 ? len : RT_TRAP_BUF_SIZE - 1;

    if (n != 0)
        memcpy(rt_trap_msg, msg, n);
    rt_trap_msg[n] = '\0';
    rt_trap_len = len;
    rt_trap_caught = 1;
    longjmp(rt_trap_jmp, 1);
}

RT_NORETURN void sc_platform_abort(void)
{
    abort();
}

#endif /* RT_NO_TRAP_CAPTURE */

#endif /* SC_RT_H */
