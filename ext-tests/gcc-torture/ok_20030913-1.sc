// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030913-1.c
// tags: portable c89 needs-libc
// c-note: test is renamed tst (test is a reserved identifier); *q store,
// c-note: &g borrow of the var global, *p store and the g read are in unsafe.
var g: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fn2(q: ptr ptr i32) -> void {
    unsafe {
        *q = (&g) as ptr i32;
    }
}
fn tst() -> void {
    var p: ptr i32 = null;
    fn2((&p) as ptr ptr i32);
    unsafe {
        *p = 42;
    }
}
fn main() -> i32 {
    tst();
    unsafe {
        if (g != 42) {
            abort();
        }
    }
    exit(0);
    return 0;
}
