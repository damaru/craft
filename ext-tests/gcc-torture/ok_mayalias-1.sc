// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mayalias-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __may_alias__ attribute on the short typedef is dropped
// c-note: (SafeC check has no optimiser aliasing to defeat); short_a is
// c-note: c_short; the type-punning pointer and b[1] store are inside
// c-note: unsafe on a local pointer.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type short_a = c_short;
fn main() -> i32 {
    var a: i32 = 0x12345678;
    var b: ptr short_a = null;
    unsafe {
        b = (&a) as ptr short_a;
        b[1] = 0 as c_short;
    }
    if (a == 0x12345678) {
        abort();
    }
    exit(0);
    return 0;
}
