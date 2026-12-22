// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr109919-1.c
// tags: portable c89
// c-note: short c is zero-initialised where C leaves it
// c-note: uninitialised in its own initializer. The logical and
// c-note: bitwise expression is sequenced through temps with
// c-note: != 0 tests.
var a: i32 = 0;
fn main() -> i32 {
    var b: i32 = 1;
    while (true) {
        var av: i32 = 0;
        unsafe {
            av = a;
        }
        if (av == 0) {
            break;
        }
        var c: c_short = 0;
        var ora: bool = (av != 0) || (av != 0);
        var prod: i32 = av * (c as i32);
        var bitand: i32 = (ora as i32) & prod;
        var t: bool = (b != 0) && (bitand != 0);
        c = (t as i32) as c_short;
    }
    return 0;
}
