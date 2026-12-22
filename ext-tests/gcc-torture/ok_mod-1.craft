// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mod-1.c
// tags: portable c89 needs-libc
// c-note: K&R definition f(x, y) normalized to a typed fn returning void
// c-note: (the C body falls off the end); main normalized likewise.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: i32, y: i32) -> void {
    if ((x % y) != 0) {
        abort();
    }
}
fn main() -> i32 {
    f(0 - 5, 5);
    exit(0);
    return 0;
}
