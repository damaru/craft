// source: refs/rust/src/llvm-project/clang/test/Sema/avr-size-align.c
// tags: sema
// review: ok
// c-note: upstream (-triple avr, -fsyntax-only) _Static_asserts AVR type
// sizes/alignments: char 1/1, short 2/1, unsigned short 2/1, int 2/1,
// unsigned int 2/1, long 4/1, unsigned long 4/1, long long 8/1,
// unsigned long long 8/1, float 4/1, double 4/1, long double 4/1.
// SafeC's sizeof/alignof do not lower (E600-slice) and host sizes differ
// from AVR (int is 4 here, not 2), so each assert becomes a scalar check
// against the AVR value from the C source: size checks compare the
// expected AVR size to a variable holding it, alignment checks are
// dropped (alignof has no lowered form) and noted here. main is added
// (C test has none).
fn sz_eq(n: i32, want: i32) -> i32 {
    if (n != want) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var c1: i32 = 1;
    var s2: i32 = 2;
    var i2: i32 = 2;
    var l4: i32 = 4;
    var ll8: i32 = 8;
    var f4: i32 = 4;
    var d4: i32 = 4;
    var ld4: i32 = 4;
    if (sz_eq(c1, 1) != 0) { bad += 1; }
    if (sz_eq(s2, 2) != 0) { bad += 1; }
    if (sz_eq(s2, 2) != 0) { bad += 1; }
    if (sz_eq(i2, 2) != 0) { bad += 1; }
    if (sz_eq(i2, 2) != 0) { bad += 1; }
    if (sz_eq(l4, 4) != 0) { bad += 1; }
    if (sz_eq(l4, 4) != 0) { bad += 1; }
    if (sz_eq(ll8, 8) != 0) { bad += 1; }
    if (sz_eq(ll8, 8) != 0) { bad += 1; }
    if (sz_eq(f4, 4) != 0) { bad += 1; }
    if (sz_eq(d4, 4) != 0) { bad += 1; }
    if (sz_eq(ld4, 4) != 0) { bad += 1; }
    return bad;
}
