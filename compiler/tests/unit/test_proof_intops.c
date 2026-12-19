#include "proof/intops.h"
#include "harness.h"

static void test_wrap_and_arith(void) {
    uint64_t out = 0;

    /* u8 wrap-around: 255 + 1 == 0, 0 - 1 == 255 */
    CHECK(io_bin(OP_ADD, 8, false, 255, 1, &out) == IO_OK && out == 0);
    CHECK(io_bin(OP_SUB, 8, false, 0, 1, &out) == IO_OK && out == 255);
    CHECK(io_bin(OP_MUL, 8, false, 16, 16, &out) == IO_OK && out == 0);

    /* i8 wrap-around: 127 + 1 == -128 (0x80) */
    CHECK(io_bin(OP_ADD, 8, true, 127, 1, &out) == IO_OK && out == 0x80);
    CHECK(io_sext(out, 8) == -128);

    /* i8 neg(-128) == -128 (wrapping two's complement) */
    CHECK(io_un(OP_NEG, 8, true, 0x80, &out) == IO_OK && out == 0x80);

    /* u64 wrap-around */
    CHECK(io_bin(OP_ADD, 64, false, ~UINT64_C(0), 1, &out) == IO_OK && out == 0);
    CHECK(io_bin(OP_SUB, 64, false, 0, 1, &out) == IO_OK && out == ~UINT64_C(0));
}

static void test_div_rem_traps(void) {
    uint64_t out = 0;

    /* Division / remainder by zero */
    CHECK(io_bin(OP_DIV, 32, false, 10, 0, &out) == IO_TRAP_DIV0);
    CHECK(io_bin(OP_REM, 32, true, 10, 0, &out) == IO_TRAP_DIV0);

    /* Signed MIN / -1 and MIN % -1 trap at every width */
    CHECK(io_bin(OP_DIV, 8,  true, 0x80, 0xff, &out) == IO_TRAP_OVERFLOW);
    CHECK(io_bin(OP_REM, 8,  true, 0x80, 0xff, &out) == IO_TRAP_OVERFLOW);
    CHECK(io_bin(OP_DIV, 16, true, 0x8000, 0xffff, &out) == IO_TRAP_OVERFLOW);
    CHECK(io_bin(OP_DIV, 32, true, UINT64_C(0x80000000), UINT64_C(0xffffffff), &out) == IO_TRAP_OVERFLOW);
    CHECK(io_bin(OP_DIV, 64, true, UINT64_C(0x8000000000000000), ~UINT64_C(0), &out) == IO_TRAP_OVERFLOW);
    CHECK(io_bin(OP_REM, 64, true, UINT64_C(0x8000000000000000), ~UINT64_C(0), &out) == IO_TRAP_OVERFLOW);

    /* Normal signed division */
    CHECK(io_bin(OP_DIV, 8, true, (uint64_t)(-7) & 0xff, 2, &out) == IO_OK && io_sext(out, 8) == -3);
    CHECK(io_bin(OP_REM, 8, true, (uint64_t)(-7) & 0xff, 2, &out) == IO_OK && io_sext(out, 8) == -1);
}

static void test_shifts_and_casts(void) {
    uint64_t out = 0;

    /* Out-of-range shift traps */
    CHECK(io_bin(OP_SHL, 8, false, 1, 8, &out) == IO_TRAP_SHIFT);
    CHECK(io_bin(OP_SHR, 32, true, 1, 32, &out) == IO_TRAP_SHIFT);
    CHECK(io_bin(OP_SHL, 64, false, 1, 64, &out) == IO_TRAP_SHIFT);

    /* Arithmetic right shift on negative i8: -4 (0xfc) >> 1 == -2 (0xfe) */
    CHECK(io_bin(OP_SHR, 8, true, 0xfc, 1, &out) == IO_OK && out == 0xfe);
    /* Logical right shift on u8: 0xfc >> 1 == 0x7e */
    CHECK(io_bin(OP_SHR, 8, false, 0xfc, 1, &out) == IO_OK && out == 0x7e);

    /* Sign-extending vs zero-extending casts */
    CHECK(io_cast(8, true, 32, true, 0xff, &out) == IO_OK && out == UINT64_C(0xffffffff));
    CHECK(io_cast(8, false, 32, true, 0xff, &out) == IO_OK && out == 0xff);
    CHECK(io_cast(32, true, 8, false, 0x1234, &out) == IO_OK && out == 0x34);

    /* Signed vs unsigned comparisons */
    CHECK(io_cmp(8, true, 0xff, 0x01) < 0);
    CHECK(io_cmp(8, false, 0xff, 0x01) > 0);
}

int main(void) {
    test_wrap_and_arith();
    test_div_rem_traps();
    test_shifts_and_casts();
    return sc_fails != 0;
}
