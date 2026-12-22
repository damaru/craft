// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930429-2.c
// tags: portable c89 needs-libc
// c-note: K&R f(b) normalized to (i32); the int predicate result is
// c-note: converted with an explicit as i32 on the comparison.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(b: i32) -> i32 {
    return ((b >> 1) > 0) as i32;
}
fn main() -> i32 {
    if (f(9) == 0) {
        abort();
    }
    if (f(0 - 9) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
