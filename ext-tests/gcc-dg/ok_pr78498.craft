// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr78498.c
// tags: portable needs-libc
// c-note: dg-do compile -Wall; __builtin_printf keeps the mismatched "" string argument verbatim (checker does not format-check variadics). printf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn f() -> void {
    var fmt: str = "%i";
    var empty: str = "";
    printf(raw_ptr(fmt) as ptr const c_char, raw_ptr(empty) as ptr const c_char);
}
fn main() -> i32 {
    return 0;
}
