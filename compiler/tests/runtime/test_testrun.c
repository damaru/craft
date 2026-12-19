#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "safec_testrun.h"

static void t_ok(void) { }
static void t_skip(void) { sc_test_skip("optional"); }
static void t_fail(void) { sc_test_fail("boom"); }
static void t_crash(void) { abort(); }

int main(void) {
    const sc_test_case ok_suite[] = {
        { "ok_case", t_ok },
        { "skip_case", t_skip }
    };
    const sc_test_case fail_suite[] = {
        { "ok_case", t_ok },
        { "fail_case", t_fail },
        { "crash_case", t_crash }
    };
    sc_test_opts opts;

    /* Isolated pass + skip -> exit 0 */
    opts.filter = NULL;
    opts.list_only = 0;
    opts.no_isolate = 0;
    opts.timeout_ms = 5000;
    assert(sc_test_run_all(ok_suite, 2, &opts) == 0);

    /* Isolated fail + crash -> exit 1 without crashing parent */
    assert(sc_test_run_all(fail_suite, 3, &opts) == 1);

    /* Filter to only ok_case -> exit 0 */
    opts.filter = "ok_";
    assert(sc_test_run_all(fail_suite, 3, &opts) == 0);

    /* In-process (--no-isolate) pass + skip -> exit 0 */
    opts.filter = NULL;
    opts.no_isolate = 1;
    assert(sc_test_run_all(ok_suite, 2, &opts) == 0);

    puts("PASS test_testrun");
    return 0;
}
