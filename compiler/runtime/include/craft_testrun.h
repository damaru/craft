#ifndef SC_CRAFT_TESTRUN_H
#define SC_CRAFT_TESTRUN_H

#include <stddef.h>
#include <stdint.h>

/* the language dyn `craft test` runner runtime (spec/lib/test.md §6.4-§6.5, Q158). */

typedef struct sc_test_case {
    const char *name;
    void (*fn)(void);
} sc_test_case;

typedef struct sc_test_opts {
    const char *filter;
    int list_only;
    int no_isolate;
    uint64_t timeout_ms;
} sc_test_opts;

void sc_test_fail(const char *msg);
void sc_test_skip(const char *msg);
int  sc_test_run_all(const sc_test_case *cases, size_t n, const sc_test_opts *opts);

#endif
