// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000706-3.c
// tags: portable c89 needs-libc
// c-note: global c stays a var global, so baz's write and bar's read are in
// c-note: unsafe; baz dereferences its ptr i32 parameter inside unsafe;
// c-note: foo passes the address of its parameter a.
var c: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn baz(p: ptr i32) -> void {
    unsafe {
        c = *p;
    }
}
fn bar(b: i32) -> void {
    unsafe {
        if (c != 1 || b != 2) {
            abort();
        }
    }
}
fn foo(a: i32, b: i32) -> void {
    baz((&a) as ptr i32);
    bar(b);
}
fn main() -> i32 {
    foo(1, 2);
    exit(0);
    return 0;
}
