#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "base.h"
#include "intern.h"
#include "srcmap.h"
#include "strbuf.h"
#include "vec.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Runs fn in a child with stderr captured.  A request that cannot be
   represented must be reported and must abort, not wrap into a small
   allocation that the following write then overruns.  abort() must not take
   the test process down with it. */
static int aborts_with(void (*fn)(void), const char *expect) {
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

/* 2^61 elements of 8 bytes is 2^64 bytes: the element count fits in size_t
   and cap * esz wraps to 0, so the vector would claim a 2^61 capacity over a
   one-byte allocation. */
static void vec_wrap(void) {
    VEC(uint64_t) v = { 0 };

    v.v = vec_grow_(v.v, &v.cap, (size_t)1 << 61, sizeof *v.v);
    v.v[v.n++] = 1;
    free(v.v);
}

/* b->n + n + 1 wraps to 6: the reserve sees a small need and the memcpy then
   copies SIZE_MAX - 5 bytes into a 16-byte buffer. */
static void sb_wrap(void) {
    Sb b;

    sb_init(&b);
    sb_puts(&b, "0123456789");
    sb_putn(&b, "abcdefg", SIZE_MAX - 5);
    sb_free(&b);
}

static void cap_grow_wrap(void) {
    (void)base_cap_grow(8, SIZE_MAX / 4, sizeof(void *), "map entry");
}

static void calloc_n_wrap(void) {
    free(base_calloc_n((size_t)1 << 62, 8, "srcmap line table"));
}

static void realloc_n_wrap(void) {
    void *p = base_realloc_n(NULL, (size_t)1 << 61, 8, "vec");

    /* Only reached if the byte count did not wrap.  One element is always
       addressable then, so touch it instead of leaking the buffer. */
    *(char *)p = 1;
    free(p);
}

/* A NULL source with a non-zero length is reported, not left to fault inside
   memcpy. */
static void sb_null_source(void) {
    Sb b;

    sb_init(&b);
    sb_putn(&b, NULL, 1);
    sb_free(&b);
}

/* A name longer than UINT32_MAX bytes cannot be stored: Sym and Ent.len are
   uint32_t.  The check runs before the bytes are hashed, so a caller that
   names a length no buffer can hold is reported instead of read out of
   bounds. */
static void intern_name_too_long(void) {
    Interner *in = intern_new();

    (void)intern(in, "abc", (size_t)UINT32_MAX + 1);
    intern_free(in);
}

/* A file of UINT32_MAX bytes has no representable last-byte offset (Pos.off is
   uint32_t) and its len + 1 byte buffer wraps on a 32-bit host.  The check used
   to be `len > UINT32_MAX`, so exactly UINT32_MAX passed it and the copy read
   four gigabytes out of a shorter buffer. */
static void srcmap_len_too_large(void) {
    SrcMap *m = srcmap_new();

    (void)srcmap_add(m, "big.craft", "", (size_t)UINT32_MAX);
    srcmap_free(m);
}

/* The capacity that does fit is still a power-of-two capacity >= need. */
static void cap_grow_ok(void) {
    CHECK_EQ_U64(base_cap_grow(0, 1, 4, "t"), 8);
    CHECK_EQ_U64(base_cap_grow(8, 9, 4, "t"), 16);
    CHECK_EQ_U64(base_cap_grow(16, 17, 1, "t"), 32);
    CHECK(base_cap_grow(16, 1000, 1, "t") >= 1000);
    CHECK(base_cap_grow(16, 1000, 1, "t") % 16 == 0);
    /* need beyond the doubling limit takes need itself rather than wrapping */
    CHECK_EQ_U64(base_cap_grow(8, (size_t)1 << 62, 1, "t"), (size_t)1 << 62);
}

int main(void) {
    CHECK(aborts_with(vec_wrap, "vec: allocation size overflow"));
    CHECK(aborts_with(sb_wrap, "strbuf: allocation size overflow"));
    CHECK(aborts_with(cap_grow_wrap, "map entry: allocation size overflow"));
    CHECK(aborts_with(calloc_n_wrap, "srcmap line table: allocation size overflow"));
    CHECK(aborts_with(realloc_n_wrap, "vec: allocation size overflow"));
    CHECK(aborts_with(sb_null_source, "strbuf: NULL source with a non-zero length"));
    CHECK(aborts_with(intern_name_too_long, "intern: name longer than UINT32_MAX bytes"));
    CHECK(aborts_with(srcmap_len_too_large, "big.craft: file too large"));
    cap_grow_ok();
    TEST_MAIN_END()
}
