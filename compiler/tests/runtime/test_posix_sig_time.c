/* Runtime tests for the posix signal watch/raise/take/wait operations and
   the monotonic and wall clocks (spec/lib/os.md §6.5, spec/lib/time.md §9,
   spec/bindings.md §3.7). */

#define _POSIX_C_SOURCE 200809L

#include "rt.h"
#include "craft_os.h"

#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define SIG_V_INT 0
#define SIG_V_TERM 1
#define SIG_V_HUP 2
#define SIG_V_QUIT 3
#define SIG_V_USER1 4
#define SIG_V_USER2 5
#define SIG_V_ALARM 6
#define SIG_V_WINCH 7
#define SIG_V_PIPE 8

static void sleep_ms(unsigned ms)
{
    struct timespec req;

    req.tv_sec = (time_t)(ms / 1000u);
    req.tv_nsec = (long)((ms % 1000u) * 1000000u);
    while (nanosleep(&req, &req) != 0 && errno == EINTR)
        ;
}

static uint64_t mono_ms(void)
{
    uint64_t secs = 0;
    uint32_t nanos = 0;

    if (sc_time_mono(&secs, &nanos) != SC_OK)
        return 0;
    return secs * 1000u + (uint64_t)(nanos / 1000000u);
}

static void test_time_clocks(void)
{
    uint64_t ms0 = 0;
    uint64_t ms1 = 0;
    uint64_t ms2 = 0;
    uint64_t msec0 = 0;
    uint64_t msec1 = 0;
    uint32_t mns0 = 0;
    uint32_t mns1 = 0;
    int64_t ws0 = 0;
    int64_t ws1 = 0;
    uint32_t wns0 = 0;
    uint32_t wns1 = 0;
    uint32_t res = 0;
    uint32_t res1 = 0;
    int64_t delta_ns;
    int off = 0;
    int rc;
    int i;

    CHECK_EQ_INT(sc_time_mono(NULL, &mns0), -SC_E_INVAL);
    CHECK_EQ_INT(sc_time_mono(&msec0, NULL), -SC_E_INVAL);

    rc = sc_time_mono(&msec0, &mns0);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(mns0 < 1000000000u);

    for (i = 0; i < 8; i++) {
        uint64_t s = 0;
        uint32_t n = 0;

        CHECK_EQ_INT(sc_time_mono(&s, &n), SC_OK);
        CHECK(n < 1000000000u);
        CHECK(s > msec0 || (s == msec0 && n >= mns0));
        msec0 = s;
        mns0 = n;
    }

    ms0 = mono_ms();
    CHECK(ms0 != 0);
    sleep_ms(25);
    rc = sc_time_mono(&msec1, &mns1);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(mns1 < 1000000000u);
    CHECK(msec1 > msec0 || (msec1 == msec0 && mns1 >= mns0));
    delta_ns = (int64_t)(msec1 - msec0) * 1000000000LL +
               (int64_t)mns1 - (int64_t)mns0;
    CHECK(delta_ns >= 5000000LL);
    CHECK(delta_ns <= 10000000000LL);

    CHECK_EQ_INT(sc_time_wall(NULL, &wns0, &res), -SC_E_INVAL);
    CHECK_EQ_INT(sc_time_wall(&ws0, NULL, &res), -SC_E_INVAL);

    rc = sc_time_wall(&ws0, &wns0, NULL);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(wns0 < 1000000000u);
    CHECK(ws0 >= 1577836800LL);
    CHECK(ws0 <= 4102444800LL);

    rc = sc_time_wall(&ws0, &wns0, &res);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK(wns0 < 1000000000u);
    CHECK(res == 0u || (res > 0u && res <= 1000000000u));

    ms1 = mono_ms();
    sleep_ms(25);
    ms2 = mono_ms();
    CHECK(ms2 >= ms1);

    rc = sc_time_wall(&ws1, &wns1, &res1);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(wns1 < 1000000000u);
    CHECK(res1 == 0u || (res1 > 0u && res1 <= 1000000000u));
    CHECK(ws1 > ws0 || (ws1 == ws0 && wns1 >= wns0));
    delta_ns = (ws1 - ws0) * 1000000000LL + (int64_t)wns1 - (int64_t)wns0;
    CHECK(delta_ns >= 5000000LL);
    CHECK(delta_ns <= 10000000000LL);

    CHECK_EQ_INT(sc_time_local_offset(0, NULL), -SC_E_INVAL);
    rc = sc_time_local_offset(0, &off);
    CHECK(rc == SC_OK || rc == -SC_E_UNSUPPORTED);
    if (rc == SC_OK) {
        CHECK(off >= -1440);
        CHECK(off <= 1440);
    }
}

static void test_sig_watch_take_wait(void)
{
    unsigned set = (1u << SIG_V_USER1) | (1u << SIG_V_USER2);
    int id = -1;
    int dup_id = -1;
    int other_id = -1;
    uint64_t before;
    uint64_t elapsed;
    int rc;

    CHECK_EQ_INT(sc_sig_watch(0, &id), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_watch(set, NULL), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_watch(1u << 20, &id), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_pending(-1), 0);
    CHECK_EQ_INT(sc_sig_take(-1), -1);
    CHECK_EQ_INT(sc_sig_wait(-1, 0, 1), -SC_E_INVAL);

    rc = sc_sig_watch(set, &id);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(id >= 0);

    CHECK(sc_sig_pending(id) == 0u);
    CHECK_EQ_INT(sc_sig_take(id), -1);
    CHECK_EQ_INT(sc_sig_watch(1u << SIG_V_USER1, &dup_id), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_watch(1u << SIG_V_ALARM, &other_id), SC_OK);
    if (other_id >= 0) {
        CHECK(sc_sig_pending(other_id) == 0u);
        sc_sig_unwatch(other_id);
    }
    CHECK_EQ_INT(sc_sig_ignore(SIG_V_USER1), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_default(SIG_V_USER1), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_ignore(99), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_default(-1), -SC_E_INVAL);

    rc = sc_sig_wait(id, 0, 1);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);

    before = mono_ms();
    rc = sc_sig_wait(id, 25, 1);
    elapsed = mono_ms() - before;
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK(elapsed >= 10u);
    CHECK(elapsed < 10000u);

    CHECK_EQ_INT(sc_sig_raise(-1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_raise(9), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER1), SC_OK);
    CHECK((sc_sig_pending(id) & (1u << SIG_V_USER1)) != 0u);
    CHECK((sc_sig_pending(id) & (1u << SIG_V_USER2)) == 0u);
    CHECK_EQ_INT(sc_sig_take(id), SIG_V_USER1);
    CHECK(sc_sig_pending(id) == 0u);
    CHECK_EQ_INT(sc_sig_take(id), -1);

    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER2), SC_OK);
    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER1), SC_OK);
    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER1), SC_OK);
    CHECK_EQ_INT(sc_sig_take(id), SIG_V_USER1);
    CHECK_EQ_INT(sc_sig_take(id), SIG_V_USER2);
    CHECK_EQ_INT(sc_sig_take(id), -1);

    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER2), SC_OK);
    rc = sc_sig_wait(id, 0, 0);
    CHECK_EQ_INT(rc, SIG_V_USER2);
    CHECK(sc_sig_pending(id) == 0u);

    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER1), SC_OK);
    rc = sc_sig_wait(id, 1000, 1);
    CHECK_EQ_INT(rc, SIG_V_USER1);

    sc_sig_unwatch(id);
    CHECK_EQ_INT(sc_sig_ignore(SIG_V_USER1), SC_OK);
    CHECK_EQ_INT(sc_sig_raise(SIG_V_USER1), SC_OK);
    CHECK_EQ_INT(sc_sig_default(SIG_V_USER1), SC_OK);

    sc_sig_unwatch(-1);
    sc_sig_unwatch(999);
    CHECK_EQ_INT(sc_sig_pending(id), 0);
    CHECK_EQ_INT(sc_sig_take(id), -1);
    CHECK_EQ_INT(sc_sig_wait(id, 0, 1), -SC_E_INVAL);
}

static void test_sig_wait_child(void)
{
    unsigned set = 1u << SIG_V_USER1;
    int id = -1;
    pid_t pid;
    int status = 0;
    int rc;

    rc = sc_sig_watch(set, &id);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;

    pid = fork();
    if (pid < 0) {
        CHECK(0);
        sc_sig_unwatch(id);
        return;
    }
    if (pid == 0) {
        sleep_ms(50);
        if (kill(getppid(), SIGUSR1) != 0)
            _exit(2);
        _exit(0);
    }

    rc = sc_sig_wait(id, 5000, 1);
    CHECK_EQ_INT(rc, SIG_V_USER1);
    CHECK(sc_sig_pending(id) == 0u);

    for (;;) {
        pid_t w = waitpid(pid, &status, 0);

        if (w == pid)
            break;
        if (w < 0 && errno == EINTR)
            continue;
        CHECK(0);
        break;
    }
    CHECK(WIFEXITED(status));
    CHECK_EQ_INT(WEXITSTATUS(status), 0);

    sc_sig_unwatch(id);
}

static void test_sig_unwatch_restores(void)
{
    pid_t pid;
    int status = 0;

    pid = fork();
    if (pid < 0) {
        CHECK(0);
        return;
    }
    if (pid == 0) {
        int id = -1;

        if (sc_sig_watch(1u << SIG_V_USER1, &id) != SC_OK)
            _exit(3);
        sc_sig_unwatch(id);
        if (sc_sig_raise(SIG_V_USER1) != SC_OK)
            _exit(4);
        _exit(5);
    }
    for (;;) {
        pid_t w = waitpid(pid, &status, 0);

        if (w == pid)
            break;
        if (w < 0 && errno == EINTR)
            continue;
        CHECK(0);
        return;
    }
    CHECK(WIFSIGNALED(status));
    CHECK_EQ_INT(WTERMSIG(status), SIGUSR1);
}

int main(void)
{
    test_time_clocks();
    test_sig_watch_take_wait();
    test_sig_wait_child();
    test_sig_unwatch_restores();
    TEST_MAIN_END();
}
