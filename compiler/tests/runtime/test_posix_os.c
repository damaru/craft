/* Runtime tests for the posix OS binding: startup arguments, the immutable
   environment snapshot, working directory and chdir, hostname and other
   buffer-protocol queries, pid, parallelism, entropy and the stdio lock
   (spec/bindings.md §1.4, §3.1-§3.5; spec/lib/os.md §6). */
#define _POSIX_C_SOURCE 200809L

#include "rt.h"

#include "craft_os.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef int (*rt_buf_fn)(uint8_t *, size_t, size_t *);

/* Exercises the (buf, cap, need) protocol of a binding query: a NULL/0 query
   returns the full length in *need, exact-fit and larger buffers receive the
   bytes, truncation writes at most cap bytes and never past the buffer, and
   invalid buffer or need arguments return -SC_E_INVAL. */
static void check_buf_protocol(const char *label, rt_buf_fn fn,
                               const uint8_t *want, size_t wlen)
{
    size_t need;
    uint8_t *buf;
    int r;

    (void)label;
    need = (size_t)-1;
    r = fn(NULL, 0, &need);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(need, wlen);

    need = (size_t)-1;
    r = fn(NULL, 1, &need);
    CHECK_EQ_INT(r, -SC_E_INVAL);

    r = fn(NULL, 0, NULL);
    CHECK_EQ_INT(r, -SC_E_INVAL);

    buf = (uint8_t *)malloc(wlen + 8);
    if (buf == NULL) {
        CHECK(0);
        return;
    }

    /* Exact fit: the full value is copied, no byte reaches past cap. */
    memset(buf, 0xA5, wlen + 8);
    need = (size_t)-1;
    r = fn(buf, wlen, &need);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(need, wlen);
    CHECK_EQ_MEM(buf, want, wlen);
    CHECK_EQ_INT(buf[wlen], 0xA5);

    /* One byte of room plus a guard after it. */
    memset(buf, 0xA5, wlen + 8);
    need = (size_t)-1;
    r = fn(buf, wlen + 1, &need);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(need, wlen);
    CHECK_EQ_MEM(buf, want, wlen);
    CHECK_EQ_INT(buf[wlen + 1], 0xA5);

    /* Truncation reports the full length and copies only the prefix. */
    if (wlen > 0) {
        size_t cap = wlen / 2;

        memset(buf, 0xA5, wlen + 8);
        need = (size_t)-1;
        r = fn(buf, cap, &need);
        CHECK_EQ_INT(r, SC_OK);
        CHECK_EQ_U64(need, wlen);
        CHECK_EQ_MEM(buf, want, cap);
        CHECK_EQ_INT(buf[cap], 0xA5);
    }

    /* A zero-capacity buffer still reports the needed length and writes
       nothing. */
    memset(buf, 0xA5, wlen + 8);
    need = (size_t)-1;
    r = fn(buf, 0, &need);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(need, wlen);
    CHECK_EQ_INT(buf[0], 0xA5);

    free(buf);
}

static const char env_a_name[] = "CRAFT_RT_POSIX_ENV_A";
static const char env_empty_name[] = "CRAFT_RT_POSIX_ENV_EMPTY";
static const char env_absent_name[] = "CRAFT_RT_POSIX_ENV_ABSENT";

struct env_scan {
    int calls;
    int seen_a;
    int seen_empty;
    int stop_after;
    int stop_ret;
};

static int env_scan_cb(void *ctx, const uint8_t *name, size_t nl,
                       const uint8_t *val, size_t vl)
{
    struct env_scan *s = (struct env_scan *)ctx;

    s->calls++;
    if (nl == sizeof env_a_name - 1u &&
        memcmp(name, env_a_name, nl) == 0) {
        s->seen_a = (vl == 5u && memcmp(val, "first", 5u) == 0);
    }
    if (nl == sizeof env_empty_name - 1u &&
        memcmp(name, env_empty_name, nl) == 0) {
        s->seen_empty = (vl == 0u);
    }
    if (s->stop_after > 0 && s->calls >= s->stop_after)
        return s->stop_ret;
    return 0;
}

static void test_args_real(int argc, char **argv)
{
    size_t i;
    size_t count = argc > 0 ? (size_t)argc : 0u;
    size_t len;

    CHECK_EQ_U64(sc_os_argc(), count);
    for (i = 0; i < count; i++) {
        const uint8_t *p = sc_os_argv(i, &len);

        CHECK(p == (const uint8_t *)argv[i]);
        if (p != NULL) {
            CHECK_EQ_U64(len, strlen(argv[i]));
            CHECK_EQ_MEM(p, argv[i], len);
        }
    }
    len = 99u;
    CHECK(sc_os_argv(count, &len) == NULL);
    CHECK_EQ_U64(len, 0);
    if (count > 0) {
        CHECK(sc_os_argv(0, NULL) == (const uint8_t *)argv[0]);
    }
}

static void test_args_storage(int argc, char **argv)
{
    char *fake[3];
    const uint8_t *p;
    size_t len;

    fake[0] = (char *)"prog-name";
    fake[1] = (char *)"two words";
    fake[2] = (char *)"";

    sc_os_init(3, fake);
    CHECK_EQ_U64(sc_os_argc(), 3u);

    p = sc_os_argv(0, &len);
    CHECK(p == (const uint8_t *)fake[0]);
    CHECK_EQ_U64(len, 9u);
    CHECK_EQ_MEM(p, "prog-name", 9u);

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

    sc_os_init(-4, fake);
    CHECK_EQ_U64(sc_os_argc(), 0u);
    CHECK(sc_os_argv(0, &len) == NULL);

    sc_os_init(argc, argv);
}

static void test_env_snapshot(void)
{
    static const uint8_t a_key[] = "CRAFT_RT_POSIX_ENV_A";
    static const uint8_t e_key[] = "CRAFT_RT_POSIX_ENV_EMPTY";
    static const uint8_t x_key[] = "CRAFT_RT_POSIX_ENV_ABSENT";
    const uint8_t *v;
    const uint8_t *v_again;
    size_t vn;
    size_t vn_again;
    struct env_scan scan;

    v = NULL;
    vn = 99u;
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, &v, &vn), SC_OK);
    CHECK_EQ_U64(vn, 5u);
    CHECK(v != NULL);
    if (v != NULL)
        CHECK_EQ_MEM(v, "first", 5u);

    /* Empty values are present with length zero. */
    v_again = NULL;
    vn_again = 99u;
    CHECK_EQ_INT(sc_env_get(e_key, sizeof e_key - 1u, &v_again, &vn_again),
                 SC_OK);
    CHECK_EQ_U64(vn_again, 0u);
    CHECK(v_again != NULL);

    /* Absent names and names containing '=' or NUL are not found. */
    v_again = (const uint8_t *)1;
    vn_again = 99u;
    CHECK_EQ_INT(sc_env_get(x_key, sizeof x_key - 1u, &v_again, &vn_again),
                 -SC_E_NOTFOUND);
    CHECK(v_again == NULL);
    CHECK_EQ_U64(vn_again, 0u);

    CHECK_EQ_INT(sc_env_get((const uint8_t *)"A=B", 3, &v_again, &vn_again),
                 -SC_E_NOTFOUND);
    {
        static const uint8_t nul_key[] = { 'A', 0, 'B' };

        CHECK_EQ_INT(sc_env_get(nul_key, sizeof nul_key, &v_again, &vn_again),
                     -SC_E_NOTFOUND);
    }
    CHECK_EQ_INT(sc_env_get(a_key, 0, &v_again, &vn_again), -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, NULL, &vn_again),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, &v_again, NULL),
                 -SC_E_INVAL);

    /* The snapshot is immutable: changing the C environment does not move
       or change the returned bytes. */
    CHECK_EQ_INT(setenv(env_a_name, "changed", 1), 0);
    v_again = NULL;
    vn_again = 0;
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, &v_again, &vn_again),
                 SC_OK);
    CHECK(v_again == v);
    CHECK_EQ_U64(vn_again, vn);
    CHECK_EQ_MEM(v_again, "first", 5u);

    /* sc_env_set changes the C environment only, not the snapshot. */
    CHECK_EQ_INT(sc_env_set(a_key, sizeof a_key - 1u,
                            (const uint8_t *)"second", 6u), SC_OK);
    CHECK(getenv(env_a_name) != NULL &&
          strcmp(getenv(env_a_name), "second") == 0);
    v_again = NULL;
    vn_again = 0;
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, &v_again, &vn_again),
                 SC_OK);
    CHECK(v_again == v);
    CHECK_EQ_U64(vn_again, 5u);
    CHECK_EQ_MEM(v_again, "first", 5u);

    /* sc_env_remove also leaves the snapshot untouched. */
    CHECK_EQ_INT(sc_env_remove(a_key, sizeof a_key - 1u), SC_OK);
    CHECK(getenv(env_a_name) == NULL);
    v_again = NULL;
    vn_again = 0;
    CHECK_EQ_INT(sc_env_get(a_key, sizeof a_key - 1u, &v_again, &vn_again),
                 SC_OK);
    CHECK(v_again == v);
    CHECK_EQ_U64(vn_again, 5u);
    CHECK_EQ_MEM(v_again, "first", 5u);

    /* Invalid escape-hatch inputs. */
    {
        static const uint8_t bad_val[] = { 'a', 0, 'b' };
        static const uint8_t bad_key[] = { 'A', 0, 'B' };

        CHECK_EQ_INT(sc_env_set((const uint8_t *)"A=B", 3,
                                (const uint8_t *)"v", 1), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_set(a_key, 0, (const uint8_t *)"v", 1),
                     -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_set(NULL, 1, (const uint8_t *)"v", 1),
                     -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_set(bad_key, sizeof bad_key,
                                (const uint8_t *)"v", 1), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_set(a_key, sizeof a_key - 1u, bad_val,
                                sizeof bad_val), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_set(a_key, sizeof a_key - 1u, NULL, 1),
                     -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_remove((const uint8_t *)"A=B", 3), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_remove(a_key, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_remove(NULL, 1), -SC_E_INVAL);
        CHECK_EQ_INT(sc_env_remove(bad_key, sizeof bad_key), -SC_E_INVAL);
    }

    /* Iteration reads the same snapshot. */
    memset(&scan, 0, sizeof scan);
    CHECK_EQ_INT(sc_env_each(env_scan_cb, &scan), SC_OK);
    CHECK(scan.calls > 0);
    CHECK_EQ_INT(scan.seen_a, 1);
    CHECK_EQ_INT(scan.seen_empty, 1);

    /* A positive callback result stops iteration and returns SC_OK; a
       negative one is returned to the caller. */
    memset(&scan, 0, sizeof scan);
    scan.stop_after = 1;
    scan.stop_ret = 7;
    CHECK_EQ_INT(sc_env_each(env_scan_cb, &scan), SC_OK);
    CHECK_EQ_INT(scan.calls, 1);

    memset(&scan, 0, sizeof scan);
    scan.stop_after = 1;
    scan.stop_ret = -SC_E_OTHER;
    CHECK_EQ_INT(sc_env_each(env_scan_cb, &scan), -SC_E_OTHER);
    CHECK_EQ_INT(scan.calls, 1);

    CHECK_EQ_INT(sc_env_each(NULL, NULL), -SC_E_INVAL);
}

static void test_cwd_chdir(void)
{
    char saved[4096];
    char cur[4096];
    char d1s[] = "/tmp/craft-posix-os-1-XXXXXX";
    char d2s[] = "/tmp/craft-posix-os-2-XXXXXX";
    char path[4096];
    char *d1;
    char *d2;

    if (getcwd(saved, sizeof saved) == NULL) {
        CHECK(0);
        return;
    }
    check_buf_protocol("cwd", sc_os_cwd, (const uint8_t *)saved,
                       strlen(saved));

    d1 = mkdtemp(d1s);
    d2 = mkdtemp(d2s);
    CHECK(d1 != NULL);
    CHECK(d2 != NULL);

    if (d1 != NULL) {
        CHECK_EQ_INT(sc_os_chdir((const uint8_t *)d1, strlen(d1)), SC_OK);
        if (getcwd(cur, sizeof cur) != NULL) {
            check_buf_protocol("cwd after chdir", sc_os_cwd,
                               (const uint8_t *)cur, strlen(cur));
        } else {
            CHECK(0);
        }
    }
    if (d2 != NULL) {
        CHECK_EQ_INT(sc_os_chdir((const uint8_t *)d2, strlen(d2)), SC_OK);
        if (getcwd(cur, sizeof cur) != NULL) {
            check_buf_protocol("cwd in second dir", sc_os_cwd,
                               (const uint8_t *)cur, strlen(cur));
        } else {
            CHECK(0);
        }
    }

    {
        static const uint8_t bad[] = { 'a', 0, 'b' };

        CHECK_EQ_INT(sc_os_chdir(bad, sizeof bad), -SC_E_INVAL);
    }
    CHECK_EQ_INT(sc_os_chdir(NULL, 1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_os_chdir((const uint8_t *)"", 0), -SC_E_NOTFOUND);

    if (d1 != NULL) {
        int rc = snprintf(path, sizeof path, "%s/missing", d1);

        if (rc > 0 && (size_t)rc < sizeof path) {
            CHECK_EQ_INT(sc_os_chdir((const uint8_t *)path, (size_t)rc),
                         -SC_E_NOTFOUND);
        }
        rc = snprintf(path, sizeof path, "%s/afile", d1);
        if (rc > 0 && (size_t)rc < sizeof path) {
            int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0600);

            CHECK(fd >= 0);
            if (fd >= 0) {
                CHECK_EQ_INT(sc_os_chdir((const uint8_t *)path, (size_t)rc),
                             -SC_E_NOTDIR);
                close(fd);
                unlink(path);
            }
        }
    }

    CHECK_EQ_INT(sc_os_chdir((const uint8_t *)saved, strlen(saved)), SC_OK);
    if (d1 != NULL)
        rmdir(d1);
    if (d2 != NULL)
        rmdir(d2);
}

static void test_host_queries(void)
{
    char hn[1024];
    const char *tmp;
    char *home_saved;
    const char *home;

    memset(hn, 0, sizeof hn);
    if (gethostname(hn, sizeof hn - 1u) == 0) {
        hn[sizeof hn - 1u] = '\0';
        check_buf_protocol("hostname", sc_os_hostname,
                           (const uint8_t *)hn, strlen(hn));
    } else {
        CHECK(0);
    }

    tmp = getenv("TMPDIR");
    if (tmp == NULL || tmp[0] == '\0')
        tmp = "/tmp";
    check_buf_protocol("temp_dir", sc_os_temp_dir, (const uint8_t *)tmp,
                       strlen(tmp));

    home = getenv("HOME");
    home_saved = NULL;
    if (home != NULL) {
        size_t hl = strlen(home) + 1u;

        home_saved = (char *)malloc(hl);
        if (home_saved != NULL)
            memcpy(home_saved, home, hl);
    }
    if (home_saved != NULL && home_saved[0] != '\0') {
        check_buf_protocol("home_dir", sc_os_home_dir,
                           (const uint8_t *)home_saved, strlen(home_saved));
    }
    CHECK_EQ_INT(unsetenv("HOME"), 0);
    {
        size_t need = 99u;

        CHECK_EQ_INT(sc_os_home_dir(NULL, 0, &need), -SC_E_NOTFOUND);
        CHECK_EQ_U64(need, 0u);
        CHECK_EQ_INT(sc_os_home_dir(NULL, 1, &need), -SC_E_INVAL);
        CHECK_EQ_INT(sc_os_home_dir(NULL, 0, NULL), -SC_E_INVAL);
    }
    if (home_saved != NULL) {
        CHECK_EQ_INT(setenv("HOME", home_saved, 1), 0);
        free(home_saved);
    }
}

static void test_pid_parallelism_abi(void)
{
    CHECK_EQ_INT(SC_OS_ABI, 1);
    CHECK_EQ_INT(sc_os_abi_1, SC_OS_ABI);
    CHECK(sc_os_pid() != 0u);
    CHECK_EQ_U64(sc_os_pid(), (uint64_t)getpid());
    CHECK(sc_os_parallelism() >= 1u);
    sc_stdio_lock();
    sc_stdio_unlock();
}

static void test_entropy(void)
{
    uint8_t a[64];
    uint8_t b[64];

    memset(a, 0, sizeof a);
    memset(b, 0, sizeof b);
    CHECK_EQ_INT(sc_os_entropy(a, sizeof a), SC_OK);
    CHECK_EQ_INT(sc_os_entropy(b, sizeof b), SC_OK);
    CHECK(memcmp(a, b, sizeof a) != 0);

    CHECK_EQ_INT(sc_os_entropy(NULL, 0), SC_OK);

    errno = 0;
    CHECK_EQ_INT(sc_os_entropy(NULL, 8), -SC_E_INVAL);
    CHECK_EQ_INT(errno, EINVAL);
    CHECK_EQ_INT(sc_os_raw_error(), EINVAL);
}

int main(int argc, char **argv)
{
    CHECK_EQ_INT(setenv(env_a_name, "first", 1), 0);
    CHECK_EQ_INT(setenv(env_empty_name, "", 1), 0);
    CHECK_EQ_INT(unsetenv(env_absent_name), 0);

    /* First sc_os_init takes the immutable environment snapshot. */
    sc_os_init(argc, argv);

    test_args_real(argc, argv);
    test_env_snapshot();
    test_args_storage(argc, argv);
    test_cwd_chdir();
    test_host_queries();
    test_pid_parallelism_abi();
    test_entropy();

    unsetenv(env_a_name);
    unsetenv(env_empty_name);
    TEST_MAIN_END();
}
