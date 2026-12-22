// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920721-1.c
// tags: portable c89 needs-libc
// c-note: -32768 is built in i32 then cast to c_short; the division is
// c-note: done in c_long so SHORT_MIN / -1 does not overflow a short.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(a: c_short, b: c_short) -> c_long {
    return (a as c_long) / (b as c_long);
}
fn main() -> i32 {
    var ai: i32 = 0 - 32768;
    var a: c_short = ai as c_short;
    var b: c_short = 0 - 1;
    var res: c_long = f(a, b);
    if (res != 32768) { abort(); }
    exit(0);
    return 0;
}
