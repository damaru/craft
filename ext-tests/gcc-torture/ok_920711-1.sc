// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920711-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: -fwrapv/--a as a value is sequenced (decrement, then test).
// c-note: 0x80000000L goes through an i64 local (E313 for c_long
// c-note: literals above the C99 minimum width).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(var a: c_long) -> i32 {
    a -= 1;
    return (a > 0) as i32;
}
fn main() -> i32 {
    var av: i64 = 2147483648;
    var arg: c_long = av as c_long;
    if (f(arg) == 0) { abort(); }
    exit(0);
    return 0;
}
