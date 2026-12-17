// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960909-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed params. The for loop
// c-note: is written as a while loop with the increment sequenced
// c-note: in the body.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ffs(x: i32) -> i32 {
    var bit: i32 = 1;
    var mask: i32 = 1;
    if (x == 0) {
        return 0;
    }
    while ((x & mask) == 0) {
        bit += 1;
        mask <<= 1;
    }
    return bit;
}
fn f(x: i32) -> void {
    var y: i32 = ffs(x) - 1;
    if (y < 0) {
        abort();
    }
}
fn main() -> i32 {
    f(1);
    exit(0);
    return 0;
}
