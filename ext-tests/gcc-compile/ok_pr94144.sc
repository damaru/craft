// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr94144.c
// tags: portable c89
// c-note: the prototype of k (unspecified parameters) becomes
// c-note: an extern () declaration matching its call. The
// c-note: discarded-value clauses d || k() and the chained
// c-note: assignment are sequenced explicitly; global reads
// c-note: are inside unsafe. Bool results convert to i32
// c-note: before the >= comparison, as in C.
extern "C" {
    fn k() -> i32;
    fn h(d: i32) -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var z: i32 = 0;
fn c(d: i32, e: i32) -> i32 {
    var r: i32 = 0;
    if ((d != 0) && (e > 0) && (d > (5 - e))) {
        r = 0;
    } else {
        r = d + e;
    }
    return r;
}
fn f(d: c_short) -> void {
    var g: i32 = 0;
    if (!(0 < d)) {
        g = 1;
    } else {
        g = 0;
    }
    h(d as i32);
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    if (bv != 0) {
        var iarr: [1]c_uint = [0 as c_uint];
        iarr[0] = 0 as c_uint;
        g = 0;
        while (g <= 8) {
            if (d == (0 as c_short)) {
                k();
            }
            g += 1;
        }
        var zv: i32 = 0;
        unsafe {
            zv = z;
        }
        var inner: bool = !(iarr[0] <= (zv as c_uint));
        var arg0: i32 = inner as i32;
        var ge: bool = arg0 >= (d as i32);
        var first: i32 = ge as i32;
        var av: i32 = 0;
        unsafe {
            av = a;
        }
        if (c(first, d as i32) != av) {
            k();
        }
    }
}
