#include "harness.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/tc.h"

/* B09: the TyCtx/Tc pair of a Sema is cached in a per-process index and the
   Tc caches addresses into that same index -- `tc->ct` is the row's CtHost
   and `tc->wk` the row's WellKnown.  Growing the index past its first four
   rows, or compacting it when an earlier Sema is released, therefore must not
   move a row: a second compilation in one process is exactly the case this
   pins.  ASan is on by default, so a row that moved shows up as a use of
   freed memory here rather than as a silently wrong CtHost later. */

static void check_pair(Sema *s, Tc *tc) {
    CHECK(tc != NULL);
    CHECK(tc->sema == s);
    CHECK(tc->tctx != NULL);
    CHECK(tc->ct != NULL);
    CHECK(tc->ct->self == s);
}

int main(void) {
    enum { N = 6 };
    SemaOpts o;
    Sema *s[N];
    Tc *tc[N];
    size_t i;

    memset(&o, 0, sizeof o);
    /* Six contexts: the index starts at four rows, so the fifth forces the
       growth that used to move every row. */
    for (i = 0; i < N; i++) {
        s[i] = sema_new(&o);
        tc[i] = tc_for_sema(s[i]);
    }
    for (i = 0; i < N; i++)
        check_pair(s[i], tc[i]);

    /* the pair is stable across lookups */
    for (i = 0; i < N; i++)
        CHECK(tc_for_sema(s[i]) == tc[i]);

    /* releasing an earlier Sema compacts the index; the rows that move keep
       their cached addresses */
    sema_free(s[1]);
    for (i = 0; i < N; i++) {
        if (i == 1)
            continue;
        check_pair(s[i], tc[i]);
        CHECK(tc_for_sema(s[i]) == tc[i]);
    }

    for (i = 0; i < N; i++)
        if (i != 1)
            sema_free(s[i]);
    TEST_MAIN_END()
}
