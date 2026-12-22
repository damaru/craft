// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr96935.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -O; the ~3000-character comment padding is dropped (it only stresses line-map columns); __builtin_printf("%s", name) kept verbatim. printf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(name: ptr const c_char) -> void {
    var fmt: str = "%s";
    printf(raw_ptr(fmt) as ptr const c_char, name);
}
fn main() -> i32 {
    return 0;
}
