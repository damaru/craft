// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr115143-1.c
// tags: portable c89 gcc-ext
// c-note: GNU statement expression ({ ... }) is concretised into
// c-note: sequenced locals iv/jv/res. Var globals inside unsafe.
var a: c_short = 0;
var d: c_short = 0;
var b: c_char = 0;
var c: c_long = 0;
var e: c_ulong = 0;
var f: c_ulong = 0;
fn g(h: c_ulong) -> void {
    var cond1: bool = false;
    unsafe {
        var sel: c_ulong = 0;
        if (c != 0) {
            sel = e;
        } else {
            sel = b as c_ulong;
        }
        cond1 = sel != 0;
    }
    if (cond1) {
        var cond2: bool = false;
        unsafe {
            cond2 = e != 0;
        }
        if (cond2) {
            var cond3: bool = false;
            unsafe {
                cond3 = d != 0;
            }
            if (cond3) {
                unsafe {
                    var res: c_ulong = 0;
                    if (f != 0) {
                        var iv: c_ulong = 0;
                        var jv: c_ulong = 0;
                        if (d != 0) {
                            iv = f;
                        } else {
                            iv = 0;
                        }
                        if (e != 0) {
                            jv = h;
                        } else {
                            jv = 0;
                        }
                        if (iv < jv) {
                            res = iv;
                        } else {
                            res = jv;
                        }
                    }
                    a = res as c_short;
                }
            }
        }
    }
}
