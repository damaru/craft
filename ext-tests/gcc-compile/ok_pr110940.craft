// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110940.c
// tags: portable c89
// c-note: d = &a cannot be an item-level initializer (E401), so d is
// c-note: null at item level and set inside unsafe in main. extern int
// c-note: l() is an extern "C" declaration. Var globals are accessed
// c-note: inside unsafe via typed locals.
var a: i32 = 0;
var b: [1]i32 = [0];
var c: i32 = 0;
var d: ptr i32 = null;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
extern "C" {
    fn l() -> i32;
}
fn main() -> i32 {
    unsafe {
        d = (&a) as ptr i32;
    }
    var lv: i32 = l();
    if (lv != 0) {
        while (true) {
            var cg: i32 = 0;
            unsafe {
                cg = g;
            }
            if (cg == 0) {
                break;
            }
            while (true) {
                var cv: i32 = 0;
                unsafe {
                    cv = e;
                }
                if (cv == 0) {
                    break;
                }
                while (true) {
                    var ca: i32 = 0;
                    unsafe {
                        ca = a;
                    }
                    if (ca == 0) {
                        break;
                    }
                    while (true) {
                        var cf: i32 = 0;
                        unsafe {
                            cf = f;
                        }
                        if (cf == 0) {
                            break;
                        }
                        while (true) {
                            var ch: i32 = 0;
                            unsafe {
                                ch = h;
                            }
                            if (ch == 0) {
                                break;
                            }
                            while (true) {
                                var ci: i32 = 0;
                                unsafe {
                                    ci = i;
                                }
                                if (ci == 0) {
                                    break;
                                }
                                while (true) {
                                    var cc: i32 = 0;
                                    unsafe {
                                        cc = c;
                                    }
                                    if (cc == 0) {
                                        break;
                                    }
                                    while (true) {
                                        var cj: i32 = 0;
                                        unsafe {
                                            cj = j;
                                        }
                                        if (cj == 0) {
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    l();
    while (true) {
        var cc2: i32 = 0;
        unsafe {
            cc2 = c;
        }
        if (cc2 == 0) {
            break;
        }
        unsafe {
            var dv: i32 = 0;
            dv = *d;
            b[(dv as usize)] = 0;
            c += 1;
        }
    }
    return 0;
}
