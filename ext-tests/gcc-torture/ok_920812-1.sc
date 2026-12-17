// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920812-1.c
// tags: portable c89 needs-libc
// c-note: typedef int t collapses to i32 directly; switch becomes match.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(y: i32) -> i32 {
    match (y) {
        1 => { return 1; }
        default => {}
    }
    return 0;
}
fn main() -> i32 {
    if (f(1) != 1) { abort(); }
    exit(0);
    return 0;
}
