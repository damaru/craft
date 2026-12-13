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
    /* CT-C1: the reading of an unsigned value.  u64.max_value() is stored as
     * (int64_t)-1, and INT64_MIN / -1 is undefined C, so these all used to
     * take the signed path: the quotient was 0, `% 3` was -1, `< 0` was true,
     * and the 2^63 case aborted the compiler under UBSan. */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_DIV, ctv_int(cx, -1, 64, false), ctv_int(cx, 2, 64, false), at, &out), 0);
    CHECK_EQ_INT((int)out->sgn, 0);
    CHECK_EQ_INT((int)out->bits, 64);
    CHECK_EQ_INT((int)(out->as.i >> 32), 2147483647);      /* 2^63-1 */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_DIV, ctv_int(cx, (int64_t)((uint64_t)1 << 63), 64, false), ctv_int(cx, -1, 64, false), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, 0);                       /* 2^63 / (2^64-1) */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_REM, ctv_int(cx, -1, 64, false), ctv_int(cx, 3, 64, false), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, 0);                       /* (2^64-1) % 3 */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_LT, ctv_int(cx, -1, 64, false), ctv_int(cx, 0, 64, false), at, &out), 0);
    CHECK(!out->as.b);                                     /* unsigned `<` */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_GT, ctv_int(cx, -1, 64, false), ctv_int(cx, 0, 64, false), at, &out), 0);
    CHECK(out->as.b);
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_SHR, ctv_int(cx, (int64_t)((uint64_t)1 << 63), 64, false), ctv_int(cx, 63, 64, false), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, 1);                       /* logical, not arithmetic */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_SHR, ctv_int(cx, -8, 8, true), ctv_int(cx, 1, 8, true), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, -4);                      /* arithmetic for signed */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_DIV, ctv_int(cx, -128, 8, true), ctv_int(cx, -1, 8, true), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, -128);                    /* narrow MIN / -1 wraps */
    CHECK_EQ_INT(ct_arith_bin(cx, BIN_REM, ctv_int(cx, -128, 8, true), ctv_int(cx, -1, 8, true), at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, 0);
    CHECK_EQ_INT(ct_cast(cx, ctv_int(cx, -1, 32, true), 64, false, at, &out), 0);
    CHECK_EQ_INT((int)out->as.i, -1);                      /* 2^64-1 */
    CHECK_EQ_INT((int)out->sgn, 0);


    sema_free(s);
    TEST_MAIN_END()
}
