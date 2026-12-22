// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921206-1.c
// tags: portable c89 needs-libc
// c-note: sqrt/fabs/sin keep their C declarations as extern C;
// c-note: foo is declared to return int. Uninitialized locals are
// c-note: zero-initialized. The ternary bounds are sequenced
// c-note: through temps (globals sxs/sys are read inside unsafe);
// c-note: the inner sx shadows the outer sx and is renamed sx_in;
// c-note: the (short *) cast of an integer is inside unsafe.
extern "C" {
    fn sqrt(x: f64) -> f64;
    fn fabs(x: f64) -> f64;
    fn sin(x: f64) -> f64;
    fn foo(x: f64) -> i32;
}
var sxs: i32 = 0;
var sys: i32 = 0;
fn f() -> i32 {
    var l: i32 = 0;
    var sm: i32 = -52;
    var sx: i32 = 52;
    var smap: ptr c_char = null;
    l = 0;
    while (l < 9) {
        var g: f64 = 0.0;
        var cx: i32 = 0;
        var cy: i32 = 0;
        var gx: i32 = 0;
        var gy: i32 = 0;
        var x: i32 = 0;
        var y: i32 = 0;
        if ((2 as f64) > (g / (3 as f64))) {
            gx = 2;
        } else {
            gx = (g / (3 as f64)) as i32;
        }
        if ((2 as f64) > (g / (3 as f64))) {
            gy = 2;
        } else {
            gy = (g / (3 as f64)) as i32;
        }
        var y_start: i32 = 0;
        if (0 > (cy - gy)) {
            y_start = 0;
        } else {
            y_start = cy - gy;
        }
        var sysv: i32 = 0;
        var y_end: i32 = 0;
        unsafe {
            sysv = sys;
        }
        if ((sysv - 1) < (cy + gy)) {
            y_end = sysv;
        } else {
            y_end = cy + gy;
        }
        y = y_start;
        while (y <= y_end) {
            var sx_in: i32 = 0;
            if (0 > (cx - gx)) {
                sx_in = 0;
            } else {
                sx_in = cx - gx;
            }
            var sxs_v: i32 = 0;
            unsafe {
                sxs_v = sxs;
            }
            var ax: ptr c_short = null;
            unsafe {
                ax = (((y * sxs_v + sx_in) as c_long) as ptr c_short);
            }
            var x_end: i32 = 0;
            if ((sxs_v - 1) < (cx + gx)) {
                x_end = sxs_v - 1;
            } else {
                x_end = cx + gx;
            }
            x = sx_in;
            while (x <= x_end) {
                var c: f64 = 2.25;
                var z: f64 = sqrt(fabs(1.0 - c));
                var cz: f64 = 0.0;
                var cc1: f64 = 0.0;
                if (c > 1.0) {
                    cc1 = 0.0;
                } else {
                    cc1 = -10.0;
                }
                if (cc1 > z) {
                    if (c > 1.0) {
                        cz = 0.0;
                    } else {
                        cz = 1.0;
                    }
                } else {
                    cz = z;
                }
                x += 1;
            }
            y += 1;
        }
        l += 1;
    }
    l = sm;
    while (l <= sx) {
        var val: i32 = 0;
        if (l > 0) {
            var arg: f64 = (0.1 * (l as f64)) / (sx as f64);
            val = 1 + foo(sin(arg));
        } else {
            var arg2: f64 = (0.1 * (l as f64)) / (sm as f64);
            val = 1 - foo(sin(arg2));
        }
        unsafe {
            smap[l as usize] = val as c_char;
        }
        l += 1;
    }
    return 0;
}
