// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr101189.c
// tags: portable c89
// c-note: static globals become var globals read in unsafe. The
// c-note: for loop with an empty body and the bare e && d / e || b
// c-note: expression statements are sequenced as explicit tests.
var a: i32 = 0;
var b: i32 = 0;
fn main() -> i32 {
    var d: i32 = 0;
    var e: i32 = 0;
    var f: i32 = 5;
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if (av != 0) {
        f = 0;
    }
    while (f < 4) {
        f += 1;
    }
    e = f ^ (0 - f);
    var t1: bool = (e != 0) && (d != 0);
    if (t1) {
    }
    if (e == 0) {
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        var t2: bool = (bv != 0);
        if (t2) {
        }
    }
    return 0;
}
