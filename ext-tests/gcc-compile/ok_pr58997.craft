// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58997.c
// tags: portable c89
// c-note: accesses to the globals a, b, c, d, e and h are
// c-note: sequenced inside unsafe. The a ? c : 1 % a ternary
// c-note: becomes an if (the 1 % a arm is taken only when a is
// c-note: nonzero, as in C).
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var e: i32 = 0;
var d: c_short = 0;
var h: c_char = 0;
fn foo() -> void {
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    while (bv != 0) {
        var av: i32 = 0;
        var cv: i32 = 0;
        unsafe {
            av = a;
            cv = c;
        }
        var dv: c_short = 0;
        if (av != 0) {
            dv = cv as c_short;
        } else {
            dv = (1 % av) as c_short;
        }
        unsafe {
            d = dv;
            c = dv as i32;
            h = dv as c_char;
        }
        var hv: c_char = 0;
        unsafe {
            hv = h;
        }
        if (hv == (0 as c_char)) {
            var ev: i32 = 0;
            unsafe {
                ev = e;
            }
            while (ev != 0) {
                unsafe {
                    ev = e;
                }
            }
        }
        unsafe {
            bv = b;
        }
    }
}
