// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920731-1.c
// tags: portable c89 needs-libc
// c-note: The for-loop with empty body and comma update (x >>= 1, i++)
// c-note: is sequenced as shift-then-increment inside a while.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(var x: i32) -> i32 {
    var i: i32 = 0;
    while (i < 8 && ((x & 1) == 0)) {
        x = x >> 1;
        i += 1;
    }
    return i;
}
fn main() -> i32 {
    if (f(4) != 2) { abort(); }
    exit(0);
    return 0;
}
