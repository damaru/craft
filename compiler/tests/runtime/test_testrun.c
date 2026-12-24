#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "craft_testrun.h"

static void t_ok(void) { }
static void t_skip(void) { sc_test_skip("optional"); }
static void t_fail(void) { sc_test_fail("boom"); }
static void t_crash(void) { abort(); }
static void t_multi(void) {
    const char *m1 = "first failure";
    const char *m2 = "second failure";
    sc_test_record("multi.c", strlen("multi.c"), 7u, m1, strlen(m1));
    sc_test_record("multi.c", strlen("multi.c"), 9u, m2, strlen(m2));
}
static void t_hang(void) {
    volatile unsigned long n = 0;
    for (;;) {
        if (n != 0) abort();
    }
}

int main(void) {
    const sc_test_case ok_suite[] = {
        { "ok_case", "test_testrun.c", 1u, t_ok },
        { "skip_case", "test_testrun.c", 2u, t_skip }
    };
    const sc_test_case fail_suite[] = {
        { "ok_case", "test_testrun.c", 1u, t_ok },
        { "fail_case", "test_testrun.c", 2u, t_fail },
        { "crash_case", "test_testrun.c", 3u, t_crash }
    };
    const sc_test_case multi_suite[] = {
        { "multi_case", "multi.c", 1u, t_multi }
    };
    const sc_test_case hang_suite[] = {
        { "hang_case", "hang.c", 1u, t_hang }
    };
    sc_test_opts opts;
    memset(&opts, 0, sizeof opts);
    opts.seed = UINT64_C(0x5AFEC0DE5AFEC0DE);

    /* Isolated pass + skip -> exit 0 and skipped counted. */
    assert(sc_test_run_all(ok_suite, 2, &opts) == 0);

    /* Isolated fail + crash -> exit 1 without crashing parent. */
    assert(sc_test_run_all(fail_suite, 3, &opts) == 1);

    /* Multiple non-fatal records, isolated and in-process, both fail. */
    assert(sc_test_run_all(multi_suite, 1, &opts) == 1);
    opts.no_isolate = 1;
    assert(sc_test_run_all(multi_suite, 1, &opts) == 1);
    opts.no_isolate = 0;

    /* Filter to only ok_case -> exit 0; no match is an input error (2). */
    opts.filter = "ok_";
    assert(sc_test_run_all(fail_suite, 3, &opts) == 0);
    opts.filter = "no-such-test";
    assert(sc_test_run_all(fail_suite, 3, &opts) == 2);
    opts.filter = NULL;

    /* A millisecond timeout kills a hanging test and reports failure. */
    opts.timeout_ms = 50;
    assert(sc_test_run_all(hang_suite, 1, &opts) == 1);
    opts.timeout_ms = 0;

    /* The seed option is visible through the bridge used by std/test.seed(). */
    opts.seed = 1234567;
    assert(sc_test_run_all(ok_suite, 1, &opts) == 0);
    assert(sc_test_seed_get() == UINT64_C(1234567));

    /* In-process pass + skip (and its reason) -> exit 0. */
    opts.no_isolate = 1;
    assert(sc_test_run_all(ok_suite, 2, &opts) == 0);
    opts.no_isolate = 0;

    /* Listing prints names and returns 0; empty filter is still error 2. */
    opts.list_only = 1;
    assert(sc_test_run_all(ok_suite, 2, &opts) == 0);
    opts.filter = "no-such-test";
    assert(sc_test_run_all(ok_suite, 2, &opts) == 2);
    opts.filter = NULL;
    opts.list_only = 0;

    puts("PASS test_testrun");
    return 0;
}
