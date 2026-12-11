// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-4.c
// tags: portable needs-cpp needs-libc c89
// c-note: dg-do compile -std=gnu89 -Wformat; the test checks the GNU
// c-note: %a allocation extension in scanf (%as/%aS/%a[..]) in C90
// c-note: mode. SafeC has no format checking, so the forms type-check
// c-note: as written. #include "format.h" resolved by hand: wchar_t
// c-note: is c_int, so lsp is ptr (ptr c_int). main added.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(sp: ptr (ptr c_char), lsp: ptr (ptr c_int)) -> void {
    var r0: c_int = scanf("%as", sp);
    var r1: c_int = scanf("%aS", lsp);
    var r2: c_int = scanf("%a[bcd]", sp);
    return;
}
fn main() -> i32 {
    return 0;
}
