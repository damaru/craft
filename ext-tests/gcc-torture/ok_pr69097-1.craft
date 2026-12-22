// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69097-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: c_uint = 0;
fn main() -> i32 {
    unsafe {
        var d: i32 = b;
        var e1: i32 = ((~d) | b);
        var e2: i32 = ((~a) + e1);
        b = (~e2);
        var sh: c_uint = ((~c) >> (b as c_uint));
        a = ((~sh) as i32);
        c = ((a % b) as c_uint);
        return 0;
    }
}
