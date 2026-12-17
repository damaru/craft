// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/split-path-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: sizeof(unsigned char) * 100 is the literal 100; RGBMAX is a
// c-note: const. malloc results are cast to ptr c_uchar inside unsafe.
// c-note: *ReadPtr++ / *EritePtr++ and *(--EritePtr) are sequenced as
// c-note: dereference-then-increment (and decrement-then-dereference)
// c-note: inside unsafe. The unused Pels local is dropped.
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
}
const RGBMAX: i32 = 255;
fn tst() -> c_uchar {
    var sum: i32 = 0;
    var rp: ptr c_uchar = null;
    var wp: ptr c_uchar = null;
    unsafe {
        rp = malloc(100 as usize) as ptr c_uchar;
        wp = malloc(100 as usize) as ptr c_uchar;
    }
    for (var i: i32 = 0; i < 100; i += 1) {
        unsafe {
            *rp = ((100 - i) as c_uchar);
            rp = rp + 1;
        }
    }
    unsafe {
        rp = rp - 100;
        wp = wp;
    }
    for (var j: i32 = 0; j < 24; j += 1) {
        var xr: c_uchar = 0;
        var xg: c_uchar = 0;
        var xb: c_uchar = 0;
        var xc: c_uchar = 0;
        var xm: c_uchar = 0;
        var xy: c_uchar = 0;
        var xk: c_uchar = 0 as c_uchar;
        unsafe {
            xr = *rp;
            rp = rp + 1;
            xg = *rp;
            rp = rp + 1;
            xb = *rp;
            rp = rp + 1;
        }
        xc = ((RGBMAX - (xr as i32)) as c_uchar);
        xm = ((RGBMAX - (xg as i32)) as c_uchar);
        xy = ((RGBMAX - (xb as i32)) as c_uchar);
        if (xc < xm) {
            if (xc < xy) {
                xk = xc;
            } else {
                xk = xy;
            }
        } else {
            if (xm < xy) {
                xk = xm;
            } else {
                xk = xy;
            }
        }
        xc = ((xc as i32) - (xk as i32)) as c_uchar;
        xm = ((xm as i32) - (xk as i32)) as c_uchar;
        xy = ((xy as i32) - (xk as i32)) as c_uchar;
        unsafe {
            *wp = xc;
            wp = wp + 1;
            *wp = xm;
            wp = wp + 1;
            *wp = xy;
            wp = wp + 1;
            *wp = xk;
            wp = wp + 1;
            wp = wp - 1;
            sum = sum + (*wp as i32);
        }
    }
    return sum as c_uchar;
}
fn main() -> i32 {
    if (tst() != (196 as c_uchar)) {
        abort();
    }
    return 0;
}
