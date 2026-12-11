// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr80919.c
// tags: portable needs-libc
// c-note: dg-do compile -Wall; int a[0] has no SafeC equivalent, so &a becomes a ptr i32 variable bound to null and passed to printf verbatim (checker does not format-check variadics). printf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fn1() -> void {
    var a: ptr i32 = null;
    var f1: str = "%d\n";
    var f2: str = "%i\n";
    var f3: str = "%o\n";
    var f4: str = "%u\n";
    var f5: str = "%x\n";
    var f6: str = "%X\n";
    printf(raw_ptr(f1) as ptr const c_char, a);
    printf(raw_ptr(f2) as ptr const c_char, a);
    printf(raw_ptr(f3) as ptr const c_char, a);
    printf(raw_ptr(f4) as ptr const c_char, a);
    printf(raw_ptr(f5) as ptr const c_char, a);
    printf(raw_ptr(f6) as ptr const c_char, a);
}
fn main() -> i32 {
    return 0;
}
