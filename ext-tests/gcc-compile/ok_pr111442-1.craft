// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr111442-1.c
// tags: portable c89
// c-note: e = a ? 0 % 0 : 0 is guarded by a == null (the var global is
// c-note: null here), so the division is never evaluated; it is written
// c-note: with a variable zero divisor. e is zero-initialised (C leaves
// c-note: it uninitialised on the taken path).
var a: ptr i32 = null;
var b: i32 = 0;
fn main() -> i32 {
    var d: i32 = 1;
    var e: i32 = 0;
    if (d != 0) {
        var ap: ptr i32 = null;
        unsafe {
            ap = a;
        }
        if (ap != null) {
            var z: i32 = 0;
            e = z % z;
        }
    }
    if (d != 0) {
        unsafe {
            a = (&d) as ptr i32;
        }
    }
    d = 0 - 1;
    unsafe {
        b = d & e;
        b = (2 * e) ^ 1;
    }
    return 0;
}
