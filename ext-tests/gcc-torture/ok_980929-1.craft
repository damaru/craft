// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980929-1.c
// tags: portable c89 needs-libc
// c-note: the bare &n expression statement in the loop is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(i: i32) -> void {
    if (i != 1000) {
        abort();
    }
}
fn main() -> i32 {
    var n: i32 = 1000;
    var i: i32 = 0;
    f(n);
    for (i = 0; i < 1; i += 1) {
        f(n);
        n = 666;
    }
    exit(0);
    return 0;
}
