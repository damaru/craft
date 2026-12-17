// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20150327.c
// tags: portable c89
// c-note: b and c become var function-pointer globals read inside
// c-note: unsafe into locals before calling. fn1 falls off the end
// c-note: in C when a and p1 are both zero; a return 0 is added.
var a: i32 = 0;
var b: () -> i32 = null;
var c: () -> i32 = null;
fn fn1(p1: i32) -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if (av != 0) {
        return 0;
    }
    if (p1 != 0) {
        var cv: () -> i32 = null;
        var bv: () -> i32 = null;
        unsafe {
            cv = c;
            bv = b;
        }
        var cr: i32 = cv();
        var br2: i32 = bv();
    }
    return 0;
}
fn fn2() -> void {
    var r: i32 = fn1(0);
}
