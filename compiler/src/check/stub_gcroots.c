#include "check.h"

/* M5 GC root pass (E013/E320/E012 on gc, `traced` marking).  Stub: a later
   stage replaces this file with gcroots.c. */
int gcroots_run(CheckCx *cx, const SirBody *b) {
    (void)cx;
    (void)b;
    return 0;
}
