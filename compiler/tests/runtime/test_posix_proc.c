/* Runtime tests for the POSIX process binding (spec/lib/process.md §9,
   spec/bindings.md §3): spawn through /bin/sh -c, stdout/stderr/stdin pipes,
   pipe write and EOF, environment and working-directory spec fields, wait and
   try_wait status, timeouts, kill/force kill, cancellation-point pipe I/O,
   io_wait_any, error results and detached-child reaping.  Every child is
   waited for, killed and reaped, or detached and observed to be reaped. */
#define _POSIX_C_SOURCE 200809L

#include "rt.h"

#include "safec_os.h"

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static sc_bytes bytes(const char *s)
{
    sc_bytes b;

    b.p = (const uint8_t *)s;
    b.n = strlen(s);
    return b;
}

static void sleep_tick(void)
{
    static const struct timespec tick = { 0, 10000000L }; /* 10 ms */

    (void)nanosleep(&tick, NULL);
}

static int spawn_reader(sc_child_t *c, sc_handle_t pipes[3], uint32_t *pid)
{
    sc_proc_spec spec;
    sc_bytes argv[2];

    memset(&spec, 0, sizeof spec);
    argv[0] = bytes("-c");
    argv[1] = bytes("IFS= read -r x");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_PIPED;
    spec.stdio[1] = SC_STDIO_NULL;
    spec.stdio[2] = SC_STDIO_NULL;
    return sc_proc_spawn(&spec, c, pipes, pid);
}

static int spawn_exit(sc_child_t *c, sc_handle_t pipes[3], uint32_t *pid,
                      const char *script)
{
    sc_proc_spec spec;
    sc_bytes argv[2];

    memset(&spec, 0, sizeof spec);
    argv[0] = bytes("-c");
    argv[1] = bytes(script);
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_NULL;
    spec.stdio[1] = SC_STDIO_NULL;
    spec.stdio[2] = SC_STDIO_NULL;
    return sc_proc_spawn(&spec, c, pipes, pid);
}

static int write_pipe_all(sc_handle_t h, const void *data, size_t len,
                          size_t *total)
{
    const uint8_t *p = (const uint8_t *)data;
    size_t off = 0;

    *total = 0;
    while (off < len) {
        size_t sent = 0;
        int r = sc_fs_write(h, p + off, len - off, &sent, 1);

        if (r != SC_OK)
            return r;
        if (sent == 0)
            return -SC_E_OTHER;
        off += sent;
    }
    *total = off;
    return SC_OK;
}

static int read_pipe_all(sc_handle_t h, char *out, size_t cap, size_t *outlen)
{
    size_t total = 0;

    *outlen = 0;
    if (out != NULL && cap > 0)
        out[0] = '\0';
    for (;;) {
        uint8_t buf[128];
        size_t got = 0;
        int r = sc_fs_read(h, buf, sizeof buf, &got, 1);

        if (r != SC_OK)
            return r;
        if (got == 0)
            break;
        if (out != NULL && total < cap) {
            size_t room = cap - total;
            size_t n = got < room ? got : room;

            memcpy(out + total, buf, n);
        }
        total += got;
    }
    if (out != NULL && cap > 0)
        out[total < cap ? total : cap - 1u] = '\0';
    *outlen = total;
    return SC_OK;
}

static void close_handle(sc_handle_t *h)
{
    if (*h >= 0) {
        CHECK_EQ_INT(sc_fs_close(*h), SC_OK);
        *h = -1;
    }
}

static void test_spawn_pipes_and_wait(void)
{
    sc_proc_spec spec;
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_bytes argv[2];
    uint32_t pid = 0;
    char out[256];
    size_t n = 0;
    int raw = -1;
    int sig = -1;
    int done = 0;
    int r;

    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    argv[0] = bytes("-c");
    argv[1] = bytes("printf out; printf err >&2; exit 5");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_NULL;
    spec.stdio[1] = SC_STDIO_PIPED;
    spec.stdio[2] = SC_STDIO_PIPED;

    r = sc_proc_spawn(&spec, &c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    CHECK(pid > 0);
    if (r == SC_OK) {
        CHECK(pipes[0] == (sc_handle_t)-1);
        CHECK(pipes[1] >= 0);
        CHECK(pipes[2] >= 0);

        memset(out, 0, sizeof out);
        CHECK_EQ_INT(read_pipe_all(pipes[1], out, sizeof out, &n), SC_OK);
        CHECK_EQ_U64(n, 3);
        CHECK_EQ_MEM(out, "out", 3);
        close_handle(&pipes[1]);

        memset(out, 0, sizeof out);
        CHECK_EQ_INT(read_pipe_all(pipes[2], out, sizeof out, &n), SC_OK);
        CHECK_EQ_U64(n, 3);
        CHECK_EQ_MEM(out, "err", 3);
        close_handle(&pipes[2]);

        r = sc_proc_wait(&c, 5000, 1, 1, &raw, &sig);
        CHECK_EQ_INT(r, SC_OK);
        CHECK_EQ_INT(raw, 5);
        CHECK_EQ_INT(sig, 0);

        /* Status remains available after reaping. */
        done = 0;
        raw = -1;
        sig = -1;
        CHECK_EQ_INT(sc_proc_try_wait(&c, &done, &raw, &sig), SC_OK);
        CHECK_EQ_INT(done, 1);
        CHECK_EQ_INT(raw, 5);
        CHECK_EQ_INT(sig, 0);
        raw = -1;
        sig = -1;
        CHECK_EQ_INT(sc_proc_wait(&c, 0, 1, 0, &raw, &sig), SC_OK);
        CHECK_EQ_INT(raw, 5);
        CHECK_EQ_INT(sig, 0);
    }
    close_handle(&pipes[0]);
    close_handle(&pipes[1]);
    close_handle(&pipes[2]);
}

static void test_pipe_write_and_io_wait(void)
{
    sc_proc_spec spec;
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_bytes argv[2];
    uint32_t pid = 0;
    char out[256];
    size_t n = 0;
    size_t sent = 0;
    size_t ready = 99;
    int raw = -1;
    int sig = -1;
    int r;

    /* No handles list with a non-zero count is invalid. */
    CHECK_EQ_INT(sc_io_wait_any(NULL, 1, 0, 1, &ready), -SC_E_INVAL);

    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    argv[0] = bytes("-c");
    argv[1] = bytes("IFS= read -r line; printf 'got:%s' \"$line\"");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_PIPED;
    spec.stdio[1] = SC_STDIO_PIPED;
    spec.stdio[2] = SC_STDIO_NULL;

    r = sc_proc_spawn(&spec, &c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    CHECK(pid > 0);
    if (r != SC_OK)
        return;
    CHECK(pipes[0] >= 0);
    CHECK(pipes[1] >= 0);
    CHECK(pipes[2] == (sc_handle_t)-1);

    /* The child is blocked in read, so its stdout has nothing yet. */
    ready = 99;
    CHECK_EQ_INT(sc_io_wait_any(&pipes[1], 1, 0, 1, &ready),
                 -SC_E_TIMEDOUT);

    r = write_pipe_all(pipes[0], "abc\n", 4, &sent);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(sent, 4);
    close_handle(&pipes[0]);

    ready = 99;
    r = sc_io_wait_any(&pipes[1], 1, 5000, 1, &ready);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(ready, 0);

    memset(out, 0, sizeof out);
    CHECK_EQ_INT(read_pipe_all(pipes[1], out, sizeof out, &n), SC_OK);
    CHECK_EQ_U64(n, 7);
    CHECK_EQ_MEM(out, "got:abc", 7);
    close_handle(&pipes[1]);

    CHECK_EQ_INT(sc_proc_wait(&c, 5000, 1, 0, &raw, &sig), SC_OK);
    CHECK_EQ_INT(raw, 0);
    CHECK_EQ_INT(sig, 0);
    close_handle(&pipes[0]);
    close_handle(&pipes[2]);
}

static void test_broken_pipe(void)
{
    sc_proc_spec spec;
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_bytes argv[2];
    uint32_t pid = 0;
    size_t sent = 0;
    int raw = -1;
    int sig = -1;
    int r;

    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    argv[0] = bytes("-c");
    argv[1] = bytes("exit 0");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_PIPED;
    spec.stdio[1] = SC_STDIO_NULL;
    spec.stdio[2] = SC_STDIO_NULL;
    r = sc_proc_spawn(&spec, &c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    if (r != SC_OK)
        return;
    CHECK(pipes[0] >= 0);
    CHECK(pipes[1] == (sc_handle_t)-1);
    CHECK(pipes[2] == (sc_handle_t)-1);

    CHECK_EQ_INT(sc_proc_wait(&c, 5000, 1, 0, &raw, &sig), SC_OK);
    CHECK_EQ_INT(raw, 0);
    CHECK_EQ_INT(sig, 0);

    /* No reader remains: the parent's non-blocking write sees EPIPE. */
    sent = 99;
    r = sc_fs_write(pipes[0], "z", 1, &sent, 1);
    CHECK_EQ_INT(r, -SC_E_PIPE);
    CHECK_EQ_U64(sent, 0);
    close_handle(&pipes[0]);
}

static void test_env_and_dir(void)
{
    sc_proc_spec spec;
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_bytes argv[2];
    sc_bytes env[1];
    uint32_t pid = 0;
    char out[256];
    size_t n = 0;
    int raw = -1;
    int sig = -1;
    int r;

    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    argv[0] = bytes("-c");
    argv[1] = bytes("printf '%s' \"$FOO\"");
    env[0] = bytes("FOO=bar");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.env = env;
    spec.envc = 1;
    spec.stdio[0] = SC_STDIO_NULL;
    spec.stdio[1] = SC_STDIO_PIPED;
    spec.stdio[2] = SC_STDIO_NULL;

    r = sc_proc_spawn(&spec, &c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        memset(out, 0, sizeof out);
        CHECK_EQ_INT(read_pipe_all(pipes[1], out, sizeof out, &n), SC_OK);
        CHECK_EQ_U64(n, 3);
        CHECK_EQ_MEM(out, "bar", 3);
        close_handle(&pipes[1]);
        CHECK_EQ_INT(sc_proc_wait(&c, 5000, 1, 0, &raw, &sig), SC_OK);
        CHECK_EQ_INT(raw, 0);
        CHECK_EQ_INT(sig, 0);
    }
    close_handle(&pipes[1]);

    /* A working directory that does not exist fails the spawn. */
    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    argv[0] = bytes("-c");
    argv[1] = bytes("exit 0");
    spec.prog = bytes("/bin/sh");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[0] = SC_STDIO_NULL;
    spec.stdio[1] = SC_STDIO_NULL;
    spec.stdio[2] = SC_STDIO_NULL;
    spec.dir = bytes("/definitely/no/such/safec-directory");
    spec.has_dir = 1;
    CHECK_EQ_INT(sc_proc_spawn(&spec, &c, pipes, &pid), -SC_E_NOTFOUND);
    CHECK_EQ_U64(pid, 0);
    CHECK(pipes[0] == (sc_handle_t)-1);
    CHECK(pipes[1] == (sc_handle_t)-1);
    CHECK(pipes[2] == (sc_handle_t)-1);
}

static void test_spawn_errors(void)
{
    sc_proc_spec spec;
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_bytes argv[2];
    sc_bytes env[1];
    uint32_t pid = 0;

    memset(&spec, 0, sizeof spec);
    memset(&c, 0, sizeof c);
    spec.prog = bytes("/definitely/no/such/safec-program");
    spec.stdio[0] = SC_STDIO_NULL;
    spec.stdio[1] = SC_STDIO_NULL;
    spec.stdio[2] = SC_STDIO_NULL;
    CHECK_EQ_INT(sc_proc_spawn(&spec, &c, pipes, &pid), -SC_E_NOTFOUND);
    CHECK_EQ_U64(pid, 0);
    CHECK(pipes[0] == (sc_handle_t)-1);

    CHECK_EQ_INT(sc_proc_spawn(NULL, &c, pipes, &pid), -SC_E_INVAL);
    CHECK_EQ_INT(sc_proc_spawn(&spec, NULL, pipes, &pid), -SC_E_INVAL);

    spec.prog = bytes("/bin/sh");
    argv[0] = bytes("-c");
    argv[1] = bytes("exit 0");
    spec.argv = argv;
    spec.argc = 2;
    spec.stdio[1] = 99;
    CHECK_EQ_INT(sc_proc_spawn(&spec, &c, pipes, &pid), -SC_E_INVAL);
    spec.stdio[1] = SC_STDIO_NULL;

    env[0] = bytes("NO_EQUALS");
    spec.env = env;
    spec.envc = 1;
    CHECK_EQ_INT(sc_proc_spawn(&spec, &c, pipes, &pid), -SC_E_INVAL);
    spec.env = NULL;
    spec.envc = 0;

    /* A program string with an interior NUL is invalid input. */
    {
        static const uint8_t badprog[] = { '/', 'b', 'i', 'n', 0, 's', 'h' };

        spec.prog.p = badprog;
        spec.prog.n = sizeof badprog;
        CHECK_EQ_INT(sc_proc_spawn(&spec, &c, pipes, &pid), -SC_E_INVAL);
    }
}

static void test_try_wait_status(void)
{
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    uint32_t pid = 0;
    int raw = -1;
    int sig = -1;
    int done = 0;
    int r;
    int i;

    memset(&c, 0, sizeof c);
    r = spawn_exit(&c, pipes, &pid, "exit 7");
    CHECK_EQ_INT(r, SC_OK);
    if (r != SC_OK)
        return;

    for (i = 0; i < 500; i++) {
        raw = -1;
        sig = -1;
        done = 0;
        r = sc_proc_try_wait(&c, &done, &raw, &sig);
        CHECK_EQ_INT(r, SC_OK);
        if (r != SC_OK || done)
            break;
        sleep_tick();
    }
    CHECK_EQ_INT(done, 1);
    CHECK_EQ_INT(raw, 7);
    CHECK_EQ_INT(sig, 0);

    raw = -1;
    sig = -1;
    CHECK_EQ_INT(sc_proc_wait(&c, 5000, 1, 1, &raw, &sig), SC_OK);
    CHECK_EQ_INT(raw, 7);
    CHECK_EQ_INT(sig, 0);
}

static void test_timeout_and_kill(void)
{
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    sc_child_t zero;
    uint32_t pid = 0;
    int raw = -1;
    int sig = -1;
    int done = 1;
    int r;

    memset(&c, 0, sizeof c);
    r = spawn_reader(&c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        CHECK(pid > 0);
        CHECK(pipes[0] >= 0);

        /* The child blocks on its stdin pipe, so both timeouts expire. */
        raw = -1;
        sig = -1;
        CHECK_EQ_INT(sc_proc_wait(&c, 0, 1, 0, &raw, &sig),
                     -SC_E_TIMEDOUT);
        CHECK_EQ_INT(sc_proc_wait(&c, 25, 1, 0, &raw, &sig),
                     -SC_E_TIMEDOUT);
        CHECK_EQ_INT(sc_proc_try_wait(&c, &done, &raw, &sig), SC_OK);
        CHECK_EQ_INT(done, 0);

        CHECK_EQ_INT(sc_proc_kill(&c, 0), SC_OK);
        raw = -1;
        sig = -1;
        r = sc_proc_wait(&c, 5000, 1, 0, &raw, &sig);
        CHECK_EQ_INT(r, SC_OK);
        CHECK_EQ_INT(sig, 1);
        CHECK_EQ_INT(raw, SIGTERM);
        close_handle(&pipes[0]);

        /* Killing an already reaped child is a no-op. */
        CHECK_EQ_INT(sc_proc_kill(&c, 1), SC_OK);
    }
    close_handle(&pipes[0]);

    memset(&c, 0, sizeof c);
    pipes[0] = -1;
    pipes[1] = -1;
    pipes[2] = -1;
    r = spawn_reader(&c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        CHECK_EQ_INT(sc_proc_kill(&c, 1), SC_OK);
        raw = -1;
        sig = -1;
        r = sc_proc_wait(&c, 5000, 1, 0, &raw, &sig);
        CHECK_EQ_INT(r, SC_OK);
        CHECK_EQ_INT(sig, 1);
        CHECK_EQ_INT(raw, SIGKILL);
        close_handle(&pipes[0]);
    }
    close_handle(&pipes[0]);

    memset(&zero, 0, sizeof zero);
    CHECK_EQ_INT(sc_proc_kill(&zero, 0), -SC_E_INVAL);
    CHECK_EQ_INT(sc_proc_kill(NULL, 0), -SC_E_INVAL);
    CHECK_EQ_INT(sc_proc_try_wait(&zero, &done, &raw, &sig),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_proc_wait(&zero, 0, 1, 0, &raw, &sig),
                 -SC_E_INVAL);
}

static void test_system(void)
{
    static const uint8_t nulcmd[] = { 'e', 'c', 'h', 'o', 0, 'x' };
    int raw = -99;

    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 3", 6u, &raw), SC_OK);
    CHECK_EQ_INT(raw, 3);
    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"kill -TERM $$", 13u, &raw),
                 SC_OK);
    CHECK_EQ_INT(raw, -SIGTERM);
    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 0", 6u, NULL), SC_OK);
    CHECK_EQ_INT(sc_proc_system(nulcmd, sizeof nulcmd, &raw), -SC_E_INVAL);
    CHECK_EQ_INT(sc_proc_system(NULL, 1u, &raw), -SC_E_INVAL);
}

static void test_detach_reaping(void)
{
    sc_child_t c;
    sc_handle_t pipes[3] = { -1, -1, -1 };
    uint32_t pid = 0;
    int reaped = 0;
    int i;
    int r;

    memset(&c, 0, sizeof c);
    r = spawn_reader(&c, pipes, &pid);
    CHECK_EQ_INT(r, SC_OK);
    if (r != SC_OK)
        return;
    CHECK(pid > 0);
    CHECK(pipes[0] >= 0);

    sc_proc_detach(&c);
    sc_proc_detach(NULL);

    /* Closing the child's stdin lets the waiting shell finish. */
    close_handle(&pipes[0]);

    for (i = 0; i < 500; i++) {
        /* Any sc_proc_* call reaps finished detached children first. */
        (void)sc_proc_kill(NULL, 0);
        if (kill((pid_t)pid, 0) != 0 && errno == ESRCH) {
            reaped = 1;
            break;
        }
        sleep_tick();
    }
    CHECK_EQ_INT(reaped, 1);
    if (!reaped) {
        /* Best effort cleanup so a failure leaves no zombie behind. */
        while (waitpid((pid_t)pid, NULL, 0) < 0 && errno == EINTR)
            ;
    }
}

int main(void)
{
    test_spawn_pipes_and_wait();
    test_pipe_write_and_io_wait();
    test_broken_pipe();
    test_env_and_dir();
    test_spawn_errors();
    test_try_wait_status();
    test_timeout_and_kill();
    test_system();
    test_detach_reaping();
    TEST_MAIN_END();
}
