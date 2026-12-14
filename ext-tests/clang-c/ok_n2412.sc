// source: refs/rust/src/llvm-project/clang/test/C/C23/n2412.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify -ffreestanding -std=c23, expected-no-diagnostics,
// over <limits.h> width macros in _Static_asserts (two's complement, N2412):
// BOOL_WIDTH==1 (the GH117348 bug made it 8), CHAR_WIDTH==SCHAR_WIDTH==
// UCHAR_WIDTH==CHAR_BIT, USHRT/UINT_WIDTH>=16, ULONG_WIDTH>=32,
// ULLONG_WIDTH>=64, BITINT_MAXWIDTH>=ULLONG_WIDTH, MB_LEN_MAX>=1. SafeC has
// no _Static_assert and no <limits.h> width macros, so each macro becomes a
// plain i32 const with its LP64 value (CHAR_BIT=8, widths 16/32/64/64,
// BITINT_MAXWIDTH=64, MB_LEN_MAX=1 as the guaranteed minimum) and each
// static_assert becomes a runtime equality/inequality check in main (added;
// the C test has none), keeping the asserted relations rather than the
// literal macro values where the C only states an inequality.
const BOOL_WIDTH2412: i32 = 1;
const CHAR_WIDTH2412: i32 = 8;
const SCHAR_WIDTH2412: i32 = 8;
const UCHAR_WIDTH2412: i32 = 8;
const CHAR_BIT2412: i32 = 8;
const USHRT_WIDTH2412: i32 = 16;
const UINT_WIDTH2412: i32 = 32;
const ULONG_WIDTH2412: i32 = 64;
const ULLONG_WIDTH2412: i32 = 64;
const BITINT_MAXWIDTH2412: i32 = 64;
const MB_LEN_MAX2412: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (BOOL_WIDTH2412 != 1) { bad += 1; }
    if (CHAR_WIDTH2412 != SCHAR_WIDTH2412) { bad += 1; }
    if (CHAR_WIDTH2412 != UCHAR_WIDTH2412) { bad += 1; }
    if (CHAR_WIDTH2412 != CHAR_BIT2412) { bad += 1; }
    if (USHRT_WIDTH2412 < 16) { bad += 1; }
    if (UINT_WIDTH2412 < 16) { bad += 1; }
    if (ULONG_WIDTH2412 < 32) { bad += 1; }
    if (ULLONG_WIDTH2412 < 64) { bad += 1; }
    if (BITINT_MAXWIDTH2412 < ULLONG_WIDTH2412) { bad += 1; }
    if (MB_LEN_MAX2412 < 1) { bad += 1; }
    return bad;
}
