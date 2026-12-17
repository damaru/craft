// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931002-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GNU nested functions t0, t1 and t2 are lifted to top-level
// c-note: fns (SafeC has no nested functions or trampolines); f takes
// c-note: an () -> void function value.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn t0() -> void {
}
fn f(func: () -> void) -> void {
    func();
}
fn t1() -> void {
    f(t0);
}
fn t2() -> void {
    t1();
}
fn main() -> i32 {
    t1();
    t1();
    t2();
    exit(0);
    return 0;
}
