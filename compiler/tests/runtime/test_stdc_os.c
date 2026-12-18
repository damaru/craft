/* Runtime tests for the stdc (C99-only) OS binding profile: the capability
   surface, startup arguments, getenv-backed env_get, signal watching and
   polling wait slices, the wall clock, system(), entropy hook forwarding and
   error paths (spec/bindings.md §1.4, §3.1-§3.7; spec/lib/os.md §9.3;
   spec/lib/time.md §9; spec/lib/process.md §9). */
#define _POSIX_C_SOURCE 200809L

#include "rt.h"

#include "safec_os.h"
#include "safec_platform.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* The stdc binding has no generator of its own: sc_os_entropy forwards to the
   platform hook (spec/bindings.md §6.3).  This test supplies the hook. */
static int entropy_calls;
static int entropy_rc;

int sc_platform_entropy(uint8_t *buf, size_t n)
{
    size_t i;

    entropy_calls++;
    if (entropy_rc != SC_OK)
        return entropy_rc;
    if (buf == NULL && n > 0)
        return -SC_E_INVAL;
    for (i = 0; i < n; i++)
        buf[i] = (uint8_t)((0x5Au + i * 3u) & 0xffu);
    return SC_OK;
}

static void stdc_raw_handler(int s)
{
    (void)s;
}

static uint64_t mono_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u +
           (uint64_t)ts.tv_nsec / 1000000u;
}

static void test_profile_caps(void)
{
    CHECK_EQ_INT(SC_OS_ABI, 1);
    CHECK_EQ_INT(sc_os_abi_1, SC_OS_ABI);

    CHECK_EQ_INT(SC_HAS_ARGS, 1);
    CHECK_EQ_INT(SC_HAS_ENV_READ, 1);
    CHECK_EQ_INT(SC_HAS_ENV, 0);
    CHECK_EQ_INT(SC_HAS_CWD, 0);
    CHECK_EQ_INT(SC_HAS_SIGNALS, 1);
    CHECK_EQ_INT(SC_HAS_SIGNALS_POSIX, 0);
    CHECK_EQ_INT(SC_HAS_ENTROPY, 0);
    CHECK_EQ_INT(SC_HAS_FS_STDC, 1);
    CHECK_EQ_INT(SC_HAS_FS, 0);
    CHECK_EQ_INT(SC_HAS_SYMLINK, 0);
    CHECK_EQ_INT(SC_HAS_PROCESS, 0);
    CHECK_EQ_INT(SC_HAS_SHELL, 1);
    CHECK_EQ_INT(SC_HAS_CLOCK_MONO, 0);
    CHECK_EQ_INT(SC_HAS_CLOCK_WALL, 1);
    CHECK_EQ_INT(SC_HAS_LOCAL_TZ, 0);
    CHECK_EQ_INT(SC_HAS_NET, 0);

    sc_stdio_lock();
    sc_stdio_unlock();
}

static void test_args(int argc, char **argv)
{
    char *fake[3];
    const uint8_t *p;
    size_t len;

    CHECK_EQ_U64(sc_os_argc(), argc > 0 ? (size_t)argc : 0u);
    if (argc > 0) {
        p = sc_os_argv(0, &len);
        CHECK(p == (const uint8_t *)argv[0]);
        if (p != NULL) {
            CHECK_EQ_U64(len, strlen(argv[0]));
            CHECK_EQ_MEM(p, argv[0], len);
        }
    }

    fake[0] = (char *)"stdc-prog";
    fake[1] = (char *)"two words";
    fake[2] = (char *)"";

    sc_os_init(3, fake);
    CHECK_EQ_U64(sc_os_argc(), 3u);

    p = sc_os_argv(0, &len);
    CHECK(p == (const uint8_t *)fake[0]);
    CHECK_EQ_U64(len, 9u);
    CHECK_EQ_MEM(p, "stdc-prog", 9u);

    p = sc_os_argv(1, &len);
    CHECK(p == (const uint8_t *)fake[1]);
    CHECK_EQ_U64(len, 9u);
    CHECK_EQ_MEM(p, "two words", 9u);

    p = sc_os_argv(2, &len);
    CHECK(p == (const uint8_t *)fake[2]);
    CHECK_EQ_U64(len, 0u);

    len = 99u;
    CHECK(sc_os_argv(3, &len) == NULL);
    CHECK_EQ_U64(len, 0u);
    CHECK(sc_os_argv(0, NULL) == (const uint8_t *)fake[0]);

    sc_os_init(0, NULL);
    CHECK_EQ_U64(sc_os_argc(), 0u);
    len = 99u;
    CHECK(sc_os_argv(0, &len) == NULL);
    CHECK_EQ_U64(len, 0u);

    sc_os_init(-3, fake);
    CHECK_EQ_U64(sc_os_argc(), 0u);

    sc_os_init(argc, argv);
}

static int env_noop_cb(void *ctx, const uint8_t *name, size_t nl,
                       const uint8_t *val, size_t vl)
{
    (void)ctx;
    (void)name;
    (void)nl;
    (void)val;
    (void)vl;
    return 0;
}

static void test_env_get(void)
{
    static const uint8_t key[] = "SAFEC_RT_STDC_ENV";
    static const uint8_t empty_key[] = "SAFEC_RT_STDC_EMPTY";
    static const uint8_t absent_key[] = "SAFEC_RT_STDC_ABSENT";
    static const uint8_t bad_key[] = { 'A', 0, 'B' };
    const uint8_t *v;
    size_t vn;
    char long_key[301];

    CHECK_EQ_INT(setenv((const char *)key, "value", 1), 0);
    CHECK_EQ_INT(setenv((const char *)empty_key, "", 1), 0);
    CHECK_EQ_INT(unsetenv((const char *)absent_key), 0);

    v = NULL;
    vn = 99u;
    CHECK_EQ_INT(sc_env_get(key, sizeof key - 1u, &v, &vn), SC_OK);
    CHECK_EQ_U64(vn, 5u);
    CHECK(v != NULL);
    if (v != NULL)
        CHECK_EQ_MEM(v, "value", 5u);

    v = NULL;
    vn = 99u;
    CHECK_EQ_INT(sc_env_get(empty_key, sizeof empty_key - 1u, &v, &vn), SC_OK);
    CHECK_EQ_U64(vn, 0u);

    /* getenv is read live by the stdc profile. */
    CHECK_EQ_INT(setenv((const char *)key, "second", 1), 0);
    v = NULL;
    vn = 0;
    CHECK_EQ_INT(sc_env_get(key, sizeof key - 1u, &v, &vn), SC_OK);
    CHECK_EQ_U64(vn, 6u);
    if (v != NULL)
        CHECK_EQ_MEM(v, "second", 6u);

    v = (const uint8_t *)1;
    vn = 99u;
    CHECK_EQ_INT(sc_env_get(absent_key, sizeof absent_key - 1u, &v, &vn),
                 -SC_E_NOTFOUND);
    CHECK(v == NULL);
    CHECK_EQ_U64(vn, 0u);

    CHECK_EQ_INT(sc_env_get((const uint8_t *)"A=B", 3, &v, &vn),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_env_get(bad_key, sizeof bad_key, &v, &vn),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_env_get(key, 0, &v, &vn), -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_env_get(key, sizeof key - 1u, NULL, &vn), -SC_E_INVAL);
    CHECK_EQ_INT(sc_env_get(key, sizeof key - 1u, &v, NULL), -SC_E_INVAL);

    /* Keys longer than the binding's stack buffer exercise the heap path. */
    memset(long_key, 'K', 300u);
    long_key[300] = '\0';
    CHECK_EQ_INT(setenv(long_key, "longval", 1), 0);
    v = NULL;
    vn = 0;
    CHECK_EQ_INT(sc_env_get((const uint8_t *)long_key, 300u, &v, &vn),
                 SC_OK);
    CHECK_EQ_U64(vn, 7u);
    if (v != NULL)
        CHECK_EQ_MEM(v, "longval", 7u);
    CHECK_EQ_INT(unsetenv(long_key), 0);

    /* C99 has no portable environment enumeration. */
    CHECK_EQ_INT(sc_env_each(env_noop_cb, NULL), -SC_E_UNSUPPORTED);
    CHECK_EQ_INT(sc_env_each(NULL, NULL), -SC_E_INVAL);

    CHECK_EQ_INT(unsetenv((const char *)key), 0);
    CHECK_EQ_INT(unsetenv((const char *)empty_key), 0);
}

static void test_signals_polling(void)
{
    int id1 = -1;
    int id2 = -1;
    void *prev = NULL;
    uint64_t t0;
    uint64_t t1;

    CHECK_EQ_INT(sc_sig_watch(0u, &id1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_watch(1u << 9, &id1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_watch(1u << 2, &id1), -SC_E_UNSUPPORTED);
    CHECK_EQ_INT(sc_sig_watch(1u << 0, NULL), -SC_E_INVAL);

    CHECK_EQ_INT(sc_sig_watch(1u << 0, &id1), SC_OK);
    CHECK(id1 >= 0);
    CHECK_EQ_INT(sc_sig_ignore(0), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_raw_install(0, stdc_raw_handler, &prev),
                 -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_watch(1u << 0, &id2), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_watch(1u << 1, &id2), SC_OK);
    CHECK(id2 >= 0);
    CHECK(id1 != id2);

    CHECK_EQ_U64(sc_sig_pending(id1), 0u);
    CHECK_EQ_U64(sc_sig_pending(id2), 0u);
    CHECK_EQ_INT(sc_sig_take(id1), -1);
    CHECK_EQ_INT(sc_sig_take(id2), -1);

    /* A delivered signal is sticky until taken, coalescing repeats. */
    CHECK_EQ_INT(raise(SIGINT), 0);
    CHECK_EQ_U64(sc_sig_pending(id1), 1u);
    CHECK_EQ_U64(sc_sig_pending(id2), 0u);
    CHECK_EQ_INT(sc_sig_take(id2), -1);
    CHECK_EQ_INT(sc_sig_take(id1), 0);
    CHECK_EQ_U64(sc_sig_pending(id1), 0u);
    CHECK_EQ_INT(sc_sig_take(id1), -1);

    CHECK_EQ_INT(raise(SIGINT), 0);
    CHECK_EQ_INT(raise(SIGINT), 0);
    CHECK_EQ_U64(sc_sig_pending(id1), 1u);
    CHECK_EQ_INT(sc_sig_take(id1), 0);
    CHECK_EQ_U64(sc_sig_pending(id1), 0u);

    CHECK_EQ_INT(raise(SIGTERM), 0);
    CHECK_EQ_INT(raise(SIGTERM), 0);
    CHECK_EQ_U64(sc_sig_pending(id2), 2u);
    CHECK_EQ_U64(sc_sig_pending(id1), 0u);
    CHECK_EQ_INT(sc_sig_take(id2), 1);
    CHECK_EQ_U64(sc_sig_pending(id2), 0u);
    CHECK_EQ_INT(sc_sig_take(id2), -1);

    /* wait returns a pending signal at once. */
    CHECK_EQ_INT(raise(SIGINT), 0);
    CHECK_EQ_INT(sc_sig_wait(id1, 500u, 1), 0);
    CHECK_EQ_U64(sc_sig_pending(id1), 0u);

    /* wait_timeout polls in poll_interval_ms slices until the timeout. */
    t0 = mono_ms();
    CHECK_EQ_INT(sc_sig_wait(id1, 30u, 1), -SC_E_TIMEDOUT);
    t1 = mono_ms();
    CHECK(t1 >= t0);
    CHECK(t1 - t0 >= 20u);
    CHECK(t1 - t0 < 5000u);

    /* A zero timeout polls once and returns timed out. */
    t0 = mono_ms();
    CHECK_EQ_INT(sc_sig_wait(id1, 0u, 1), -SC_E_TIMEDOUT);
    t1 = mono_ms();
    CHECK(t1 >= t0);
    CHECK(t1 - t0 < 1000u);

    /* Invalid ids. */
    CHECK_EQ_U64(sc_sig_pending(-1), 0u);
    CHECK_EQ_U64(sc_sig_pending(9999), 0u);
    CHECK_EQ_INT(sc_sig_take(-1), -1);
    CHECK_EQ_INT(sc_sig_wait(-1, 0u, 1), -SC_E_INVAL);

    sc_sig_unwatch(id2);
    CHECK_EQ_U64(sc_sig_pending(id2), 0u);
    CHECK_EQ_INT(sc_sig_take(id2), -1);
    CHECK_EQ_INT(sc_sig_wait(id2, 0u, 1), -SC_E_INVAL);

    sc_sig_unwatch(id1);
    CHECK_EQ_U64(sc_sig_pending(id1), 0u);
    CHECK_EQ_INT(sc_sig_take(id1), -1);
    CHECK_EQ_INT(sc_sig_wait(id1, 0u, 1), -SC_E_INVAL);

    /* Unwatching an unused or out-of-range id is ignored. */
    sc_sig_unwatch(id1);
    sc_sig_unwatch(-1);
    sc_sig_unwatch(9999);

    /* Ignore/default/raise and the raw handler swap work for the two
       supported variants, with the same watch/raw exclusivity. */
    CHECK_EQ_INT(sc_sig_ignore(-1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_ignore(2), -SC_E_UNSUPPORTED);
    CHECK_EQ_INT(sc_sig_default(9), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_raise(-1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_raise(2), -SC_E_UNSUPPORTED);
    CHECK_EQ_INT(sc_sig_ignore(0), SC_OK);
    CHECK_EQ_INT(sc_sig_raise(0), SC_OK);
    CHECK_EQ_INT(sc_sig_default(0), SC_OK);
    CHECK_EQ_INT(sc_sig_raw_install(0, stdc_raw_handler, &prev), SC_OK);
    CHECK_EQ_INT(sc_sig_raw_install(0, stdc_raw_handler, &prev),
                 -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_watch(1u << 0, &id1), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_sig_raw_restore(0, prev), SC_OK);
    CHECK_EQ_INT(sc_sig_raw_restore(0, prev), -SC_E_INVAL);
    CHECK_EQ_INT(sc_sig_default(0), SC_OK);
}

static void test_wall_clock(void)
{
    int64_t secs = 0;
    int64_t secs2 = 0;
    uint32_t nanos = 99u;
    uint32_t res = 0;
    time_t t;

    CHECK_EQ_INT(sc_time_wall(NULL, &nanos, &res), -SC_E_INVAL);
    CHECK_EQ_INT(sc_time_wall(&secs, NULL, &res), -SC_E_INVAL);

    errno = 0;
    CHECK_EQ_INT(sc_time_wall(NULL, &nanos, &res), -SC_E_INVAL);
    CHECK_EQ_INT(errno, EINVAL);
    CHECK_EQ_INT(sc_os_raw_error(), EINVAL);

    t = time(NULL);
    CHECK_EQ_INT(sc_time_wall(&secs, &nanos, &res), SC_OK);
    CHECK(secs >= (int64_t)t - 5);
    CHECK(secs <= (int64_t)t + 5);
    CHECK_EQ_U64(nanos, 0u);
    CHECK_EQ_U64(res, 1000000000u);

    /* res_ns is optional; the profile reports whole seconds. */
    CHECK_EQ_INT(sc_time_wall(&secs2, &nanos, NULL), SC_OK);
    CHECK(secs2 >= secs - 1);
    CHECK_EQ_U64(nanos, 0u);
}

static void test_system(void)
{
    int raw = -99;

    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 0", 6u, &raw), SC_OK);
    CHECK_EQ_INT(raw, 0);

    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 0", 6u, NULL), SC_OK);

    /* For a nonzero exit the stdc profile passes the C99 system() value
       through as raw; only its meaning as a failure is portable. */
    raw = -99;
    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 3", 6u, &raw), SC_OK);
    CHECK(raw != 0);
    CHECK_EQ_INT(sc_proc_system((const uint8_t *)"exit 3", 6u, NULL), SC_OK);

    raw = 123;
    CHECK_EQ_INT(sc_proc_system(NULL, 1u, &raw), -SC_E_INVAL);
    {
        static const uint8_t bad[] = { 'e', 'c', 'h', 'o', ' ', 0, 'x' };

        CHECK_EQ_INT(sc_proc_system(bad, sizeof bad, &raw), -SC_E_INVAL);
    }
}

static void test_entropy(void)
{
    uint8_t buf[16];
    size_t i;

    entropy_calls = 0;
    entropy_rc = SC_OK;
    memset(buf, 0, sizeof buf);
    CHECK_EQ_INT(sc_os_entropy(buf, sizeof buf), SC_OK);
    CHECK_EQ_INT(entropy_calls, 1);
    for (i = 0; i < sizeof buf; i++) {
        CHECK_EQ_INT(buf[i], (int)(uint8_t)((0x5Au + i * 3u) & 0xffu));
    }

    CHECK_EQ_INT(sc_os_entropy(NULL, 0), SC_OK);
    CHECK_EQ_INT(entropy_calls, 1);

    errno = 0;
    entropy_calls = 0;
    CHECK_EQ_INT(sc_os_entropy(NULL, 4), -SC_E_INVAL);
    CHECK_EQ_INT(entropy_calls, 0);
    CHECK_EQ_INT(errno, EINVAL);
    CHECK_EQ_INT(sc_os_raw_error(), EINVAL);

    entropy_calls = 0;
    entropy_rc = -SC_E_OTHER;
    CHECK_EQ_INT(sc_os_entropy(buf, sizeof buf), -SC_E_OTHER);
    CHECK_EQ_INT(entropy_calls, 1);
    entropy_rc = SC_OK;
}

int main(int argc, char **argv)
{
    sc_os_init(argc, argv);

    test_profile_caps();
    test_args(argc, argv);
    test_env_get();
    test_signals_polling();
    test_wall_clock();
    test_system();
    test_entropy();

    TEST_MAIN_END();
}
