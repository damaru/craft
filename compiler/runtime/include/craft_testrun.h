#ifndef SC_CRAFT_TESTRUN_H
#define SC_CRAFT_TESTRUN_H

#include <stddef.h>
#include <stdint.h>

/* `craft test` runner runtime (spec/lib/test.md §6.4-§6.5). */

typedef struct sc_test_case {
    const char *name;
    const char *file;
    uint32_t line;
    void (*fn)(void);
} sc_test_case;

typedef struct sc_test_opts {
    const char *filter;
    int list_only;
    int no_isolate;
    uint64_t timeout_ms;
    uint64_t seed;
} sc_test_opts;

/* Legacy direct C hooks: record a failure or a skip for the active test. */
void sc_test_fail(const char *msg);
void sc_test_skip(const char *msg);

/* Bridge called by std/test assertions and skip/fail macros.  Length-taking
 * forms so non-UTF-8 / interior-NUL bytes in file names and messages work. */
void sc_test_record(const char *file, size_t file_len, uint32_t line,
                    const char *msg, size_t msg_len);
void sc_test_skip_record(const char *reason, size_t reason_len);
int  sc_test_is_active(void);

uint64_t sc_test_seed_get(void);
void sc_test_seed_set(uint64_t seed);

int  sc_test_run_all(const sc_test_case *cases, size_t n, const sc_test_opts *opts);

#endif /* SC_CRAFT_TESTRUN_H */
