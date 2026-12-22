/* Runtime tests for the hosted platform hooks and the errno shim:
   sc_platform_trap writes the exact bytes to stderr, sc_platform_abort ends
   the process with SIGABRT, and sc_errno_get/set see the C errno
   (spec/bindings.md §1.1, §6). */
#define _POSIX_C_SOURCE 200809L

#define RT_NO_TRAP_CAPTURE
#include "rt.h"

#include "craft_platform.h"
#include "craft_trap.h"

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    unsigned char buf[1024];
    size_t len;
    int exited;
    int code;
    int signaled;
    int sig;
} Capture;

static const char g_line[] = "file.craft:1:2: trap: unreachable\n";
static const unsigned char g_binary[] = { 'a', 0x00, 'b', '\n' };

static void run_child(void (*fn)(void), Capture *c)
{
    int fds[2];
    pid_t pid;
    int status;

    c->len = 0;
    c->exited = 0;
    c->code = -1;
    c->signaled = 0;
    c->sig = 0;

    if (pipe(fds) != 0) {
        CHECK(0);
        return;
    }
    pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        CHECK(0);
        return;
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
    for (;;) {
        unsigned char drop[64];
        unsigned char *dst;
        size_t room;
        ssize_t n;

        room = sizeof c->buf - c->len;
        if (room > 0) {
            dst = c->buf + c->len;
        } else {
            dst = drop;
            room = sizeof drop;
        }
        n = read(fds[0], dst, room);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        if (dst != drop)
            c->len += (size_t)n;
    }
    close(fds[0]);
    do {
        pid_t w = waitpid(pid, &status, 0);

        if (w == pid)
            break;
        if (w < 0 && errno == EINTR)
            continue;
        CHECK(0);
        return;
    } while (1);
    if (WIFEXITED(status)) {
        c->exited = 1;
        c->code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        c->signaled = 1;
        c->sig = WTERMSIG(status);
    }
}

static void child_trap_only(void)
{
    sc_platform_trap((const uint8_t *)g_line, sizeof g_line - 1u);
}

static void child_trap_empty(void)
{
    sc_platform_trap((const uint8_t *)g_line, 0);
}

static void child_trap_binary(void)
{
    sc_platform_trap(g_binary, sizeof g_binary);
}

static void child_trap_then_abort(void)
{
    sc_platform_trap((const uint8_t *)g_line, sizeof g_line - 1u);
    sc_platform_abort();
}

static void child_abort_only(void)
{
    sc_platform_abort();
}

static void child_trap_routine(void)
{
    sc_trap("x.craft", 1, 2, SC_TRAP_UNREACHABLE);
}

static void test_platform_trap(void)
{
    Capture c;

    run_child(child_trap_only, &c);
    CHECK(c.exited);
    CHECK_EQ_INT(c.code, 0);
    CHECK_EQ_U64(c.len, sizeof g_line - 1u);
    CHECK_EQ_MEM(c.buf, g_line, sizeof g_line - 1u);

    run_child(child_trap_binary, &c);
    CHECK(c.exited);
    CHECK_EQ_INT(c.code, 0);
    CHECK_EQ_U64(c.len, sizeof g_binary);
    CHECK_EQ_MEM(c.buf, g_binary, sizeof g_binary);

    run_child(child_trap_empty, &c);
    CHECK(c.exited);
    CHECK_EQ_INT(c.code, 0);
    CHECK_EQ_U64(c.len, 0);

    run_child(child_trap_then_abort, &c);
    CHECK(c.signaled);
    CHECK_EQ_INT(c.sig, SIGABRT);
    CHECK_EQ_U64(c.len, sizeof g_line - 1u);
    CHECK_EQ_MEM(c.buf, g_line, sizeof g_line - 1u);

    /* A trap routine must call the trap hook first and the abort hook next;
       calling abort first or returning would fail the status check. */
    run_child(child_trap_routine, &c);
    CHECK(c.signaled);
    CHECK_EQ_INT(c.sig, SIGABRT);
    {
        static const char want[] = "x.craft:1:2: trap: unreachable\n";

        CHECK_EQ_U64(c.len, sizeof want - 1u);
        CHECK_EQ_MEM(c.buf, want, sizeof want - 1u);
    }
}

static void test_platform_abort(void)
{
    Capture c;

    run_child(child_abort_only, &c);
    CHECK(c.signaled);
    CHECK_EQ_INT(c.sig, SIGABRT);
    CHECK(!c.exited);
    CHECK_EQ_U64(c.len, 0);
}

static void test_errno_shim(void)
{
    errno = 0;
    sc_errno_set(EINVAL);
    CHECK_EQ_INT(errno, EINVAL);
    CHECK_EQ_INT(sc_errno_get(), EINVAL);

    errno = ERANGE;
    CHECK_EQ_INT(sc_errno_get(), ERANGE);

    sc_errno_set(ENOENT);
    CHECK_EQ_INT(sc_errno_get(), ENOENT);
    CHECK_EQ_INT(errno, ENOENT);

    sc_errno_set(0);
    CHECK_EQ_INT(errno, 0);
    CHECK_EQ_INT(sc_errno_get(), 0);
}

int main(void)
{
    test_platform_trap();
    test_platform_abort();
    test_errno_shim();
    TEST_MAIN_END();
}
