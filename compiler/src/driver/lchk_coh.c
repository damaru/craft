#include "link.h"

/* Program check 1 (rules.md H.2/H.3): coherence across units.  M8h fills
   this file; until then the link check accepts every program. */
int lchk_coh(LinkCtx *c) {
    (void)c;
    return 0;
}
