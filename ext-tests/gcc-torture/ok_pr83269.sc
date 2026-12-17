// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr83269.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #if guard is resolved by hand (true here); volatile is
// c-note: dropped; 0x80000000L is composed as 2147483647 + 1 in c_longlong
// c-note: (E313 for the literal); the expression is sequenced
// c-note: through i32/c_longlong temporaries matching the C casts.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: c_uchar = 1 as c_uchar;
    var b: c_longlong = (2147483647 as c_longlong) + (1 as c_longlong);
    var nb: i32 = ((0 as c_longlong) - b) as i32;
    var prod: i32 = (0 - 2147483647) * (a as i32);
    var diff: i32 = nb - prod;
    var c1: i32 = 0 - diff;
    if (c1 != 1) {
        abort();
    }
    return 0;
}
