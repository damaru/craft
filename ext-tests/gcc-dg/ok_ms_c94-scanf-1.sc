// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c94-scanf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile on *-*-mingw* -std=iso9899:199409 -pedantic
// c-note: -Wformat; checks C94 wide scanf conversions %lc, %ls and %l[]
// c-note: are accepted without warning. SafeC has no format checking and
// c-note: no preprocessor, so #include "format.h" (USE_SYSTEM_FORMATS)
// c-note: is resolved by hand (only scanf used): wchar_t is c_int (the
// c-note: 32-bit wide spelling of ok_c94-scanf-1.sc), so wchar_t *
// c-note: becomes ptr c_int. The checker does not validate format
// c-note: strings against variadic arguments, so the form type-checks.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ls: ptr c_int) -> void {
    var r0: c_int = scanf("%lc%ls%l[abc]", ls, ls, ls);
    return;
}
fn main() -> i32 {
    return 0;
}
