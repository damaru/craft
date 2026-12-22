// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70005.c
// tags: portable c89 needs-libc
// c-note: assignments embedded in initialiser expressions are
// c-note: sequenced into temporaries; logical operators producing
// c-note: int values are materialised as 0/1.
extern "C" {
    fn abort() -> void;
}
var a: c_uchar = 6;
var b: i32 = 0;
var c: i32 = 0;
fn fn1() -> void {
    unsafe {
        var i: i32 = if (((a as i32)) > 1) { 1 } else { (a as i32) };
        var bt: i32 = a as i32;
        b = bt;
        var ct: i32 = if (((a as i32)) != 0 && bt != 0) { 1 } else { 0 };
        c = ct;
        var j: i32 = 6 & ct;
        var d: i32 = 0;
        var e: i32 = a as i32;
        var f: i32 = ~c;
        var g: i32 = if (b != 0 || (a as i32) != 0) { 1 } else { 0 };
        var h: c_uchar = ((~(a as i32)) as c_uchar);
        if ((a as i32) != 0) {
            f = j;
        }
        if ((h as i32) != 0 && g != 0) {
            d = a as i32;
        }
        var lhs: i32 = ((-(~(f * d * (h as i32)))) + c);
        var rhs: i32 = if (e != 0 || i != 0) { 1 } else { 0 };
        var lg: i32 = if (lhs != 0 && rhs != 0) { 1 } else { 0 };
        i = lg ^ f;
        if (i != 1) {
            abort();
        }
    }
}
fn main() -> i32 {
    fn1();
    return 0;
}
