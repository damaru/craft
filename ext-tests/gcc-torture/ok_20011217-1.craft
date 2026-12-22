// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011217-1.c
// tags: portable c89 needs-libc
// c-note: x-- inside (y > x--) is sequenced explicitly: compare first, then
// c-note: decrement x; the comparison is bool, != 1 fails only when false.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: f64 = 1.0;
    var y: f64 = 2.0;
    var b: bool = y > x;
    x = x - 1.0;
    if !b {
        abort();
    }
    exit(0);
    return 0;
}
