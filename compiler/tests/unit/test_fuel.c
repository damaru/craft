#include "harness.h"
#include "ct/ct_int.h"
#include "sema/sema.h"

#include <string.h>

static CtCtx *cx_new(Sema *s, uint64_t budget) {
    CtCtx *cx = arena_alloc(s->arena, sizeof *cx);

    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->budget = budget;
    cx->max_depth = 4;
    return cx;
}

int main(void) {
    Sema *s = sema_new(NULL);
    CtCtx *cx = cx_new(s, 10);
    Pos at = { 0, 0 };

    CHECK_EQ_INT(ct_step(cx, at), 0);
    CHECK_EQ_INT((int)cx->steps, 1);
    for (int i = 0; i < 20; i++)
        (void)ct_step(cx, at);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E600 */
    sema_free(s);

    s = sema_new(NULL);
    cx = cx_new(s, 1000);
    CHECK_EQ_INT(ct_frame_push(cx, NULL, at, NULL), 0);
    CHECK_EQ_INT(ct_frame_push(cx, NULL, at, NULL), 0);
    CHECK_EQ_INT(ct_frame_push(cx, NULL, at, NULL), 0);
    CHECK_EQ_INT(ct_frame_push(cx, NULL, at, NULL), 0);
    CHECK_EQ_INT(ct_frame_push(cx, NULL, at, NULL), 1);            /* depth 4 exceeded */
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);  /* E600 */
    ct_frame_pop(cx);
    CHECK_EQ_INT((int)cx->nframes, 3);
    sema_free(s);

    TEST_MAIN_END()
}
