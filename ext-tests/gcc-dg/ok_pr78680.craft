// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr78680.c
// tags: portable needs-libc
// c-note: dg-do compile -Wall; line-spliced multi-line format literal written out directly with its embedded newlines; %ld with no argument kept verbatim (checker does not format-check variadics). printf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fn1() -> void {
    var fmt: str = "\n     %ld.\n        2\n";
    printf(raw_ptr(fmt) as ptr const c_char);
}
fn main() -> i32 {
    return 0;
}
