// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr80422.c
// tags: portable c89
// c-note: The ternary in fn1 is sequenced with an if and early
// c-note: returns. k = c && b keeps the && on != 0 forms cast back
// c-note: to i32. f &= e > (fn1(k) && j) is sequenced through the
// c-note: comparison value. The uninitialised j is zero-initialised.
// c-note: All globals are accessed inside unsafe.
var a: i32 = 0;
var c: i32 = 0;
var f: i32 = 0;
var b: c_short = 0;
var d: c_short = 0;
var e: c_short = 0;
fn fn1(h: i32) -> i32 {
    unsafe {
        if ((a > 2) || (h > a)) {
            return h;
        }
        return (h << a);
    }
}
fn fn2() -> void {
    unsafe {
        while (true) {
            var j: i32 = 0;
            var k: i32 = 0;
            var kb: bool = ((c != 0) && (b != (0 as c_short)));
            k = (kb as i32);
            var cmp: i32 = (((fn1(k) != 0) && (j != 0)) as i32);
            if ((e as i32) > cmp) {
                f = (f & 1);
            } else {
                f = (f & 0);
            }
            if (d == (0 as c_short)) {
                break;
            }
        }
    }
}
fn main() -> i32 {
    fn2();
    return 0;
}
