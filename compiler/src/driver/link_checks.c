/* The program-check table (spec/modules-and-tooling.md section 5). lower owns
   the cnames and prelude rows; the coherence row is the linker's and the proofdeps
   and gate rows are the proof stage's, filled in their own files. A other stages adds
   its row to this table only. */

#include "link.h"

const LinkCheck link_checks[] = {
    { "cnames", lchk_cnames },
    { "prelude", lchk_prelude },
    { "coherence", lchk_coh },
    { "proofdeps", lchk_proofdeps },
    { "gate", lchk_gate },
    { NULL, NULL }
};

int link_checks_run(const LinkCtx *c) {
    size_t i;

    if (!c)
        return 2;
    for (i = 0; link_checks[i].name; i++) {
        int rc;

        if (!link_checks[i].run)
            continue;
        rc = link_checks[i].run((LinkCtx *)c);
        if (rc != 0)
            return rc;
    }
    return 0;
}
