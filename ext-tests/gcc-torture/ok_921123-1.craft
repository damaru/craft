// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921123-1.c
// tags: portable c89 needs-libc
// c-note: K&R f normalized; --x as a value is sequenced into an explicit
// c-note: c_short decrement.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(p: ptr c_short) -> i32 {
    var x: c_short = 0;
    unsafe { x = *p; }
    x = (x - 1) as c_short;
    var neg: i32 = (x < 0) as i32;
    return neg;
}
fn main() -> i32 {
    var x: c_short = 0 - 10;
    if (f((&x) as ptr c_short) == 0) { abort(); }
    exit(0);
    return 0;
}
