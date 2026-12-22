#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* P11: the prelude is fresh.  tools/check_prelude.sh (P09) regenerates
   prelude/ints.craft and prelude/laws.craft and diffs them, and parses every
   prelude unit with `craft --compiler-unit --parse-only` when build/craft
   exists.  It skips that second half with a message and succeeds when the
   driver has not been built, which is the normal case here: `make test-unit
   ONLY=test_prelude_fresh` builds this test, not `build/craft`.  So this test
   asserts exactly what the script asserts: the generators are reproducible
   from the checkout and the committed files match them. */

int main(void) {
    const char *repo = getenv("CRAFT_REPO");
    char cmd[4096];
    int rc;

    if (repo && *repo)
        snprintf(cmd, sizeof cmd, "sh '%s/compiler/tools/check_prelude.sh'", repo);
    else
        snprintf(cmd, sizeof cmd, "sh tools/check_prelude.sh");

    fflush(NULL);
    rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "test_prelude_fresh: `%s` failed (status %d)\n", cmd, rc);
        sc_fails++;
    }
    TEST_MAIN_END()
}
