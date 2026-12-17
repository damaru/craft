// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested function f2 is lifted to a top-level fn
// c-note: f2_fn (SafeC has no nested functions or trampolines); it
// c-note: captures nothing. g is defined before f.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f2_fn(a: i32, b: i32) -> i32 {
    return (a > b) as i32;
}
fn g(a: i32, b: i32, gi: (i32, i32) -> i32) -> i32 {
    if (gi(a, b) != 0) {
        return a;
    }
    return b;
}
fn f() -> void {
    if (g(1, 2, f2_fn) != 2) {
        abort();
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
