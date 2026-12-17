// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr112303.c
// tags: portable c89
// c-note: var globals are read and written inside unsafe. The loop
// c-note: variable ii is renamed (name i is a global).
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: ptr ptr i32 = null;
var h: i32 = 0;
var c: c_char = 0;
fn foo() -> ptr i32 {
    for (var ii: i32 = 0; ii < 3; ii += 1) {
        unsafe {
            h = 0;
        }
        while (true) {
            var hv: i32 = 0;
            unsafe {
                hv = h;
            }
            if (!(hv < 2)) {
                break;
            }
            unsafe {
                h += 1;
            }
        }
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        if (bv == 0) {
            break;
        }
    }
    while (true) {
        var fv: i32 = 0;
        unsafe {
            fv = f;
        }
        if (fv == 0) {
            break;
        }
        while (true) {
            var ev: i32 = 0;
            unsafe {
                ev = e;
            }
            if (ev == 0) {
                break;
            }
            unsafe {
                c = 0;
            }
            while (true) {
                var dv: i32 = 0;
                unsafe {
                    dv = d;
                }
                if (dv == 0) {
                    break;
                }
                while (true) {
                    var av: i32 = 0;
                    unsafe {
                        av = a;
                    }
                    if (av == 0) {
                        break;
                    }
                    var rp: ptr i32 = foo();
                    unsafe {
                        *g = rp;
                    }
                }
            }
        }
    }
    var np: ptr i32 = null;
    return np;
}
