// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34070-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn f(x: c_uint) -> i32 {
    var xi: i32 = x as i32;
    return xi % 4;
}
fn main() -> i32 {
    var neg1: c_uint = (0 as c_uint) - (1 as c_uint);
    if (f(neg1) != -1) {
        abort();
    }
    return 0;
}
