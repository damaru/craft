#include "harness.h"
#include "ct/ct_int.h"
#include "sema/sema.h"

#include <string.h>

static CtCtx *cx_new(Sema *s) {
    CtCtx *cx = arena_alloc(s->arena, sizeof *cx);

    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->budget = 1000;
    cx->max_depth = 256;
    return cx;
}

int main(void) {
    Sema *s = sema_new(NULL);
    CtCtx *cx = cx_new(s);
    CtVal *out = NULL;
    Pos at = { 0, 0 };

    CHECK_EQ_INT(ct_arith_bin(cx, BIN_ADD, ctv_int(cx, 2147483647, 32, true), ctv_int(cx, 1, 32, true), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, -2147483648);            /* wraps */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_DIV, ctv_int(cx, 7, 32, true), ctv_int(cx, 0, 32, true), at, &out), 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E601 division by zero */
    cx->trapping = false;
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_SHL, ctv_int(cx, 1, 8, false), ctv_int(cx, 8, 8, false), at, &out), 1);
    cx->trapping = false;
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_LT, ctv_int(cx, -1, 32, true), ctv_int(cx, 0, 32, true), at, &out), 0);
    CHECK(out->as.b);
    CHECK_EQ_INT(ct_arith_un(cx, UN_NEG, ctv_int(cx, 5, 32, true), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, -5);
    CHECK_EQ_INT(ct_cast(cx, ctv_int(cx, 300, 32, true), 8, false, at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, 44);                      /* 300 mod 256 */

    sema_free(s);
    TEST_MAIN_END()
}
