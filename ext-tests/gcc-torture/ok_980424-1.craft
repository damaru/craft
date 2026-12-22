// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980424-1.c
// tags: portable c89 needs-libc
// c-note: global i and a are var globals; reads/writes of them in g and
// c-note: main are inside unsafe.
var i: i32 = 0;
var a: [99]i32 = [0, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(one: i32) -> void {
    if (one != 1) {
        abort();
    }
}
fn g() -> void {
    unsafe {
        f(a[i & 0x3f]);
    }
}
fn main() -> i32 {
    unsafe {
        a[0] = 1;
        i = 0x40;
    }
    g();
    exit(0);
    return 0;
}
