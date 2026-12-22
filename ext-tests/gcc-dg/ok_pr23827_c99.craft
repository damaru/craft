// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr23827_c99.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do run (-pedantic-errors); stringize xstr(0x1p+f 0x1p+l)
// c-note: resolves by hand: f/l expand to unbalanced parens, so in C99
// c-note: the tokens stringize to "0x1p+f 0x1p+l" and strcmp differs,
// c-note: hence main returns 0; written directly below. Macros are
// c-note: resolved, abort/strcmp hand externs.
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
const s: str = "0x1p+f 0x1p+l";
const s_old: str = "0x1p+( 0x1p+)";
fn main() -> i32 {
    if (strcmp(raw_ptr(s) as ptr const c_char, raw_ptr(s_old) as ptr const c_char) != 0) {
        return 0;
    } else {
        abort();
    }
    return 1;
}
