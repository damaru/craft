// source: refs/rust/src/llvm-project/clang/test/Sema/large-bit-int.c
// tags: sema
// review: ok
// c-note: upstream is -verify on aarch64 with -fexperimental-max-bitint-width
// =1024, expecting errors for bit widths above 1024 (8388609 signed,
// 0xFFFFFFFFFF unsigned) and a _Static_assert that __BITINT_MAXWIDTH__ ==
// 1024. SafeC has no _BitInt type at all, so the two in-range variables keep
// their shape with named integer lanes standing in for _BitInt(1024) /
// unsigned _BitInt(1024) and the macro becomes a const; the out-of-range
// declarations are dropped (they are the expected-error cases). main is
// added (the C test has none) and returns 0 when the width constant matches.
const MAXWIDTH: i32 = 1024;
struct Lane { lo: i32, hi: i32 }
fn main() -> i32 {
    var a: Lane = Lane { lo: 1, hi: 2 };
    var b: Lane = Lane { lo: 3, hi: 4 };
    var r: i32 = (a.lo + a.hi + b.lo + b.hi) - 10;
    if (MAXWIDTH != 1024) { return 1; }
    return r;
}
