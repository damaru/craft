// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c23-strftime-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile, -std=c23 -pedantic -Wformat: strftime acceptance
// of %Ob/%OB and a dg-warning for %Oh. SafeC has no format checking and no
// preprocessor, so #include "format.h" is resolved by hand (struct tm is
// opaque there): tm is an opaque extern "C" type and strftime is declared
// over it; the format literals go through bound str vars as
// raw_ptr(s) as ptr const c_char. The checker does not validate format
// strings, so %Oh type-checks as written. main is added (the C file is
// compile-only with no main).
extern "C" {
    type tm;
    fn strftime(s: ptr c_char, max: usize, fmt: ptr const c_char, tp: ptr const tm) -> usize;
}
fn foo(s: ptr c_char, m: usize, tp: ptr const tm) -> void {
    var f0: str = "%Ob";
    var f1: str = "%OB";
    var f2: str = "%Oh";
    var r0: usize = strftime(s, m, raw_ptr(f0) as ptr const c_char, tp);
    var r1: usize = strftime(s, m, raw_ptr(f1) as ptr const c_char, tp);
    var r2: usize = strftime(s, m, raw_ptr(f2) as ptr const c_char, tp);
    return;
}
fn main() -> i32 {
    return 0;
}
