/* Runtime tests for sc_poll_wait: timeout, readiness, and cancellation wake-up
   through the task wake object (spec/bindings.md §3.8). */

#define _POSIX_C_SOURCE 200809L

#include "rt.h"
#include "craft_os.h"
#include "craft_poll.h"
#include "craft_thread.h"
#include "single.h"

#include <pthread.h>
#include <time.h>
#include <unistd.h>

static struct sc_ctl *poll_ctl(void) {
    return sc_cur ? sc_cur : &sc_single_main;
}

static uint64_t mono_ms(void) {
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static void *cancel_main_task(void *arg) {
    struct sc_ctl *ctl = poll_ctl();
    void (*hook)(void *);
    void *harg;

    struct timespec req;

    (void)arg;
    req.tv_sec = 0;
    req.tv_nsec = 50 * 1000000L;
    (void)nanosleep(&req, NULL);
    ctl->cancelled = 1;
    hook = ctl->hook;
    harg = ctl->harg;
    if (hook)
        hook(harg);
    return NULL;
}

static void test_poll_timeout_and_ready(void) {
    sc_poll_fd fds[2];
    int p[2];
    uint64_t t0, t1;
    int rc;

    fds[0].handle = -1;
    fds[0].events = SC_POLL_IN;
    fds[0].revents = 0;
    t0 = mono_ms();
    rc = sc_poll_wait(fds, 1, 20);
    t1 = mono_ms();
    CHECK_EQ_INT(rc, 0);
    CHECK_EQ_INT(fds[0].revents, 0);
    CHECK(t1 - t0 >= 10u);

    CHECK_EQ_INT(pipe(p), 0);
    if (write(p[1], "x", 1) != 1) {
        CHECK(0);
        return;
    }
    fds[0].handle = p[0];
    fds[0].events = SC_POLL_IN;
    fds[0].revents = 0;
    rc = sc_poll_wait(fds, 1, 100);
    CHECK_EQ_INT(rc, 1);
    CHECK((fds[0].revents & SC_POLL_IN) != 0);
    close(p[0]);
    close(p[1]);
}

static void test_poll_cancelled(void) {
    sc_poll_fd fd;
    pthread_t th;
    uint64_t t0, t1;
    int rc;

    sc_cur = &sc_single_main;
    sc_single_main.cancelled = 0;
    sc_single_main.hook = NULL;
    sc_single_main.harg = NULL;

    fd.handle = -1;
    fd.events = SC_POLL_IN;
    fd.revents = 0;
    CHECK_EQ_INT(pthread_create(&th, NULL, cancel_main_task, NULL), 0);
    t0 = mono_ms();
    rc = sc_poll_wait(&fd, 1, UINT64_MAX);
    t1 = mono_ms();
    CHECK_EQ_INT(rc, -SC_E_CANCELLED);
    CHECK(t1 - t0 < 2000u);
    CHECK_EQ_INT(pthread_join(th, NULL), 0);
    sc_single_main.cancelled = 0;
    sc_single_main.hook = NULL;
    sc_single_main.harg = NULL;
}

int main(void) {
    test_poll_timeout_and_ready();
    test_poll_cancelled();
    TEST_MAIN_END();
}
