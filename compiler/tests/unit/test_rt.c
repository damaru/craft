#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "safec_bounds.h"
#include "safec_platform.h"
#include "safec_str.h"
#include "safec_trap.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Native stdlib ABI helpers (runtime/safec_rt.c). */
void *sc_rt_alloc(size_t n, size_t elem_size);
void *sc_rt_realloc(void *p, size_t new_n, size_t elem_size);
void sc_rt_free(void *p);
typedef struct { uint8_t *ptr; size_t len; } sc_slice_u8_test;
sc_slice_u8_test sc_slice_from_raw_u8(const uint8_t *p, size_t len);

/* Runs fn in a child with its stderr captured, and checks that the child died
   on SIGABRT having printed the expected trap text.  abort() must not take the
   test process down with it. */
static int traps_in_child(void (*fn)(void), const char *expect)
{
    int fds[2];
    pid_t pid;
    char buf[512];
    size_t got = 0;
    ssize_t n;
    int status;

    if (pipe(fds) != 0)
        return -1;
    pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        return -1;
    }
    if (pid == 0) {
        close(fds[0]);
        if (dup2(fds[1], STDERR_FILENO) < 0)
            _exit(127);
        close(fds[1]);
        fn();
        _exit(0);
    }
    close(fds[1]);
    while (got + 1 < sizeof buf && (n = read(fds[0], buf + got, sizeof buf - 1 - got)) > 0)
        got += (size_t)n;
    buf[got] = '\0';
    close(fds[0]);
    if (waitpid(pid, &status, 0) < 0)
        return -1;
    if (!WIFSIGNALED(status) || WTERMSIG(status) != SIGABRT)
        return 0;
    return strstr(buf, expect) != NULL;
}

/* Runs fn in a child with stderr discarded and checks that the child exited 0,
   i.e. that a legitimate alloc/free sequence did not trap. */
static int clean_in_child(void (*fn)(void))
{
    pid_t pid;
    int status;

    pid = fork();
    if (pid < 0)
        return 0;
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);

        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        fn();
        _exit(0);
    }
    if (waitpid(pid, &status, 0) < 0)
        return 0;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void *g_p;

static void child_double_free(void)
{
    sc_free(g_p);
    sc_free(g_p);
}

/* B1: free a block, allocate again so malloc would normally reuse the address,
   then free the stale pointer.  The quarantine must hold the address so the
   fresh allocation differs, and the stale free must trap. */
static void child_stale_after_realloc(void)
{
    void *stale = sc_alloc(16);
    void *fresh;

    sc_free(stale);
    fresh = sc_alloc(16);
    if (fresh == stale)
        _exit(3);                 /* quarantine did not hold the address */
    sc_free(stale);               /* must trap */
    _exit(0);
}

/* A long legitimate alloc/free run crosses the quarantine eviction point many
   times: no free may trap, including one whose address was evicted and reused. */
static void child_many_alloc_free(void)
{
    unsigned i;

    for (i = 0; i < 512; i++) {
        void *p = sc_alloc(16 + (i % 7));

        if (!p)
            _exit(4);
        sc_free(p);
    }
    _exit(0);
}

/* B2: a large block comes from the page-granular path; after free its payload
   is PROT_NONE, so touching it must fault rather than read stale bytes. */
static void child_uaf_large(void)
{
    unsigned char *p = sc_alloc((size_t)1 << 16);

    p[0] = 0x5a;
    sc_free(p);
    (void)*(volatile unsigned char *)p;   /* must fault */
    _exit(0);
}

/* Runs fn in a child and checks that it terminated abnormally (a fault or a
   trap), never by exiting 0. */
static int dies_in_child(void (*fn)(void))
{
    pid_t pid;
    int status;

    pid = fork();
    if (pid < 0)
        return 0;
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);

        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        fn();
        _exit(0);
    }
    if (waitpid(pid, &status, 0) < 0)
        return 0;
    return WIFSIGNALED(status) || (WIFEXITED(status) && WEXITSTATUS(status) != 0);
}

static void child_index_high(void)
{
    (void)sc_index_check(3, 3, "t.c", 1, 1);
}

static void child_slice_hi(void)
{
    sc_slice_check(0, 6, 1, 5, "t.c", 1, 1);
}

static void child_slice_lo_hi(void)
{
    sc_slice_check(2, 1, 1, 5, "t.c", 1, 1);
}

static void child_slice_zero_step(void)
{
    sc_slice_check(0, 1, 0, 5, "t.c", 1, 1);
}

#ifndef NDEBUG
static void child_unterminated(void)
{
    char bytes[4] = { 'x', 'y', 'z', 'q' };
    sc_str s;

    s.ptr = bytes;
    s.len = 2;
    (void)sc_cstr(s);
}
#endif

static void test_alloc(void)
{
    unsigned char *a, *b;

    a = sc_alloc(16);
    b = sc_alloc(3);
    CHECK(a != NULL);
    CHECK(b != NULL);
    CHECK(a != b);
    CHECK_EQ_U64((uintptr_t)a % (uintptr_t)_Alignof(max_align_t), 0);
    memset(a, 0xAB, 16);
    memset(b, 0xCD, 3);
    CHECK_EQ_INT(a[0], 0xAB);
    CHECK_EQ_INT(b[2], 0xCD);
    sc_free(a);
    sc_free(b);
    sc_free(NULL);
}

static void test_str(void)
{
    sc_str hello = sc_str_from_c("hello");
    sc_str hello2 = sc_str_from_c("hello");
    sc_str other = sc_str_from_c("hellO");
    static const char zeros[4] = { 'a', 0, 'b', 0 };
    sc_str lit = sc_str_lit(zeros, 3);

    CHECK_EQ_U64(hello.len, 5);
    CHECK_EQ_STR(sc_cstr(hello), "hello");
    CHECK_EQ_INT(sc_str_eq(hello, hello2), 1);
    CHECK_EQ_INT(sc_str_eq(hello, other), 0);
    CHECK_EQ_INT(sc_str_eq(hello, sc_str_from_c("hell")), 0);
    CHECK_EQ_INT(hello.len, 5);
    CHECK_EQ_INT(sc_str_eq(lit, sc_str_lit(zeros, 3)), 1);
    CHECK_EQ_U64(sc_str_from_c("").len, 0);
}

static void test_index(void)
{
    CHECK_EQ_U64(sc_index_check(0, 3, "t.c", 1, 1), 0);
    CHECK_EQ_U64(sc_index_check(2, 3, "t.c", 1, 1), 2);
    CHECK_EQ_INT(traps_in_child(child_index_high, "index 3 out of bounds for length 3"), 1);
    sc_slice_check(0, 0, 1, 0, "t.c", 1, 1);
    sc_slice_check(2, 2, 1, 5, "t.c", 1, 1);
    CHECK_EQ_INT(traps_in_child(child_slice_hi, "index 6 out of bounds for length 5"), 1);
    CHECK_EQ_INT(traps_in_child(child_slice_lo_hi, "start is after its end"), 1);
    CHECK_EQ_INT(traps_in_child(child_slice_zero_step, "step is zero"), 1);
}

/* The libsafec errno shim (ISS-690): C `errno` is a macro and cannot be named
   from SafeC, so `std/error` calls these two functions. */
static void test_platform(void)
{
    sc_errno_set(0);
    CHECK_EQ_INT(sc_errno_get(), 0);
    sc_errno_set(EDOM);
    CHECK_EQ_INT(sc_errno_get(), EDOM);
    sc_errno_set(ERANGE);
    CHECK_EQ_INT(sc_errno_get(), ERANGE);
    sc_errno_set(0);
    CHECK_EQ_INT(sc_errno_get(), 0);
}

/* The allocation/slice wrappers std/vec, std/arena, std/rc and std/str were
   written against (P1 ABI): count*elem_size allocation, resize preserving the
   old prefix, zero-count handling, and the ptr+len slice layout. */
static void test_stdlib_rt(void)
{
    uint8_t arr[4] = { 1, 2, 3, 4 };
    uint8_t *p = (uint8_t *)sc_rt_alloc(4, 4);
    uint8_t *q;
    void *z;
    sc_slice_u8_test s;
    size_t i;

    CHECK(p != NULL);
    for (i = 0; i < 16; i++)
        p[i] = (uint8_t)(i + 1);
    q = (uint8_t *)sc_rt_realloc(p, 6, 4);
    CHECK(q != NULL);
    for (i = 0; i < 16; i++)
        CHECK_EQ_INT(q[i], (uint8_t)(i + 1));
    sc_rt_free(q);
    CHECK(sc_rt_realloc(NULL, 0, 4) == NULL);
    z = sc_rt_realloc(NULL, 2, 8);
    CHECK(z != NULL);
    sc_rt_free(z);
    s = sc_slice_from_raw_u8(arr, 3);
    CHECK(s.ptr == arr);
    CHECK_EQ_U64(s.len, 3);
}

int main(void)
{
    test_alloc();
    test_str();
    test_index();
    test_platform();
    test_stdlib_rt();

    g_p = sc_alloc(8);
    CHECK(g_p != NULL);
    CHECK_EQ_INT(traps_in_child(child_stale_after_realloc, "not live"), 1);
    CHECK_EQ_INT(clean_in_child(child_many_alloc_free), 1);
    CHECK_EQ_INT(dies_in_child(child_uaf_large), 1);
    CHECK_EQ_INT(traps_in_child(child_double_free, "not live"), 1);
    sc_free(g_p);

#ifndef NDEBUG
    CHECK_EQ_INT(traps_in_child(child_unterminated, "not NUL-terminated"), 1);
#endif

    sc_program_init();
    TEST_MAIN_END();
}
