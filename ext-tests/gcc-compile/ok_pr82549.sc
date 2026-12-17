// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82549.c
// tags: portable c89
// c-note: the negative indexes b[-2] are held in an i32 local and cast
// c-note: to usize for the unsafe index, twice as written.
var a: i32 = 0;
var b: [1]i32 = [0];
fn main() -> i32 {
    var neg: i32 = -2;
    var av: i32 = 0;
    var b1: i32 = 0;
    var b2: i32 = 0;
    unsafe {
        av = a;
        b1 = b[neg as usize];
        b2 = b[neg as usize];
    }
    if (av == 0) {
        return 1;
    }
    if (b1 != 0) {
        return 1;
    }
    if (b2 != 0) {
        return 1;
    }
    return 0;
}
