// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/colors.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat -fdiagnostics-color=always; the test only
// c-note: checks that GCC's diagnostic colours match between the message
// c-note: and the underlined source range. #include "format.h" is resolved
// c-note: by hand (only printf is used), declared as a hand-written
// c-note: variadic extern "C" fn; SafeC has no format checking or
// c-note: diagnostics colouring, so the mismatched call type-checks as
// c-note: written. const char *msg is str; a str literal needs a named
// c-note: const place for raw_ptr (E306), so the format is fmt. main is
// c-note: added (compile-only C file).
const fmt: str = "hello %i";
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn test_mismatching_types(msg: str) -> void {
    var r: c_int = printf(raw_ptr(fmt) as ptr const c_char, raw_ptr(msg) as ptr const c_char);
    return;
}
fn main() -> i32 {
    return 0;
}
