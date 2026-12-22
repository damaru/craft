// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65875.c
// tags: portable c89
// c-note: long maps to c_long. Uninitialised i starts at zero. Global reads
// c-note: and writes are inside unsafe temp blocks.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
fn foo() -> void {
    var h: c_long = 0 as c_long;
    var i: c_long = 0 as c_long;
    var gv: i32 = 0;
    unsafe {
        gv = g;
    }
    if (gv < 0) {
        i = (0 as c_long) - (gv as c_long);
    }
    while (true) {
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        if (bv == 0) {
            break;
        }
        while (true) {
            var cv: i32 = 0;
            var ev: i32 = 0;
            unsafe {
                cv = c;
                ev = e;
            }
            if (cv == 0) {
                break;
            }
            if (ev != 0) {
                h = 1 as c_long;
            }
        }
    }
    while (true) {
        var fv: i32 = 0;
        var av: i32 = 0;
        unsafe {
            fv = f;
            av = a;
        }
        if (fv == 0) {
            break;
        }
        if (av != 0) {
            break;
        }
    }
    var hv: c_long = 0 as c_long;
    unsafe {
        hv = h;
    }
    if (hv > i) {
        while (hv > i) {
            unsafe {
                d = 0;
                h = h - (1 as c_long);
                hv = h;
            }
        }
    }
}
