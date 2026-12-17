// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030117-1.c
// tags: portable c89 needs-libc
// c-note: C prototypes dropped; functions are order-independent in SafeC.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(x: i32, y: i32, z: i32) -> i32 {
    return (x + y + z) / 3;
}
fn bar(x: i32, y: i32, z: i32) -> i32 {
    return foo(x * x, y * y, z * z);
}
fn main() -> i32 {
    if (foo(5, 10, 21) != 12) {
        abort();
    }
    if (bar(9, 12, 15) != 150) {
        abort();
    }
    exit(0);
    return 0;
}
