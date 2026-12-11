// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_cast-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile on *-*-mingw* -Wformat; strings cast through
// c-note: integer types should not be treated as format strings unless
// c-note: the types are pointer-width. SafeC has no format checking and
// c-note: no preprocessor, so #include "format.h" (USE_SYSTEM_FORMATS)
// c-note: is resolved by hand (only printf used). The format literal
// c-note: needs a place for raw_ptr (E306), so it is bound in a named
// c-note: const; (char *)(size_t)"%s" becomes
// c-note: ((raw_ptr(fmt) as usize) as ptr const c_char) and
// c-note: (char *)(char)"%s" becomes ((raw_ptr(fmt) as c_char) as
// c-note: ptr const c_char) (as in ok_ms_nonlit-1.sc /
// c-note: ok_ms_plus-1.sc). main is added (compile-only C file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const fmt: str = "%s";
fn f(x: i32) -> void {
    var r0: c_int = printf("%s", x);
    var r1: c_int = printf((raw_ptr(fmt) as usize) as ptr const c_char, x);
    var r2: c_int = printf((raw_ptr(fmt) as c_char) as ptr const c_char, x);
    return;
}
fn main() -> i32 {
    return 0;
}
