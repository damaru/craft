#include "link.h"

/* Program check 5 (modules-and-tooling.md section 5): the gate level.
   M7e fills this file; until then the link check accepts every program. */
int lchk_gate(LinkCtx *c) {
    (void)c;
    return 0;
}
