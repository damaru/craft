// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr89634.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; pointer arithmetic x + (1 + *x) and all
// c-note: dereferences are inside unsafe via local pointer copies;
// c-note: negative array elements are (0 as c_ulong) - N and
// c-note: __LONG_MAX__ / 8 + 1 is (((0 as c_ulong) - 1) >> 1) / 8 + 1.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr c_ulong) -> ptr c_ulong {
    var xp: ptr c_ulong = x;
    var r: ptr c_ulong = null;
    unsafe {
        r = xp + ((1 as c_ulong) + (*xp));
    }
    return r;
}
fn bar(x: ptr c_ulong) -> c_ulong {
    var xp: ptr c_ulong = x;
    var cv: c_ulong = 0 as c_ulong;
    var dv: c_ulong = 1 as c_ulong;
    var ev: c_ulong = 0 as c_ulong;
    var fv: ptr c_ulong = null;
    var gv: c_ulong = 0 as c_ulong;
    var hv: c_ulong = 0 as c_ulong;
    var iv: c_ulong = 0 as c_ulong;
    unsafe {
        ev = (*xp) - 1;
    }
    while (ev > (0 as c_ulong)) {
        var fp: ptr c_ulong = null;
        unsafe {
            fp = xp + (1 as c_ulong);
        }
        fv = foo(fp);
        iv = 1 as c_ulong;
        while (iv < ev) {
            fv = foo(fv);
            iv += 1 as c_ulong;
        }
        unsafe {
            cv = *fv;
        }
        if (cv == (2 as c_ulong)) {
            dv *= 2 as c_ulong;
        } else {
            iv = ((cv - 1) / 2) - 1;
            gv = (((2 as c_ulong) * iv) + 1) * (dv + 1) + (((2 as c_ulong) * dv) + 1);
            if (gv > hv) {
                hv = gv;
            }
            dv *= cv;
        }
        ev -= 1 as c_ulong;
    }
    return hv;
}
fn main() -> i32 {
    var a: [18]c_ulong = [4, 2, (0 as c_ulong) - 200, 200, 2, (0 as c_ulong) - 400, 400, 3, (0 as c_ulong) - 600, 0, 600, 5, (0 as c_ulong) - 100, (0 as c_ulong) - 66, 0, 66, 100, ((((0 as c_ulong) - 1) >> 1) / 8) + 1];
    if (bar((&a[0]) as ptr c_ulong) != (17 as c_ulong)) {
        abort();
    }
    return 0;
}
