// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000706-4.c
// tags: portable c89 needs-libc
// c-note: global int *c becomes var c: ptr i32 = null; foo stores &a in
// c-note: unsafe and bar reads c and dereferences *c in unsafe.
var c: ptr i32 = null;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar(b: i32) -> void {
    unsafe {
        if (*c != 1 || b != 2) {
            abort();
        }
    }
}
fn foo(a: i32, b: i32) -> void {
    unsafe {
        c = (&a) as ptr i32;
    }
    bar(b);
}
fn main() -> i32 {
    foo(1, 2);
    exit(0);
    return 0;
}
