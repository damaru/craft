// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr45034.c
// tags: portable c89 needs-libc gcc-ext
// c-note: sizeof(char) is 1 so test_neg always runs; signed char
// c-note: results are built through i32 intermediates with explicit
// c-note: casts; pointer stores go through local copies yp/vp;
// c-note: the loop condition split into staged bools (pure terms).
extern "C" {
    fn abort() -> void;
}
fn fixnum_neg(x: c_schar, py: ptr c_schar, pv: ptr i32) -> void {
    var yp: ptr c_schar = py;
    var vp: ptr i32 = pv;
    var ux: c_uchar = x as c_uchar;
    var uy: c_uchar = ((0 - (ux as i32)) as c_uchar);
    var yv: c_schar = 0;
    if ((uy as i32) <= 127) {
        yv = uy as c_schar;
    } else {
        var t: c_schar = ((255 - (uy as i32)) as c_schar);
        yv = (((-1) - (t as i32)) as c_schar);
    }
    unsafe {
        *yp = yv;
        if ((x as i32) == -128) {
            *vp = 1;
        } else {
            *vp = 0;
        }
    }
}
fn foo(x: i32, y: i32, v: i32) -> void {
    if (y < -128) {
        abort();
    }
    if (y > 127) {
        abort();
    }
}
fn test_neg() -> i32 {
    var x: c_schar = (-128) as c_schar;
    var y: c_schar = 0;
    var v: i32 = 0;
    var err: i32 = 0;
    while (true) {
        fixnum_neg(x, (&y) as ptr c_schar, (&v) as ptr i32);
        foo(x as i32, y as i32, v);
        var bad1: bool = v != 0 && (x as i32) != -128;
        var bad2: bool = v == 0 && (x as i32) == -128;
        if (bad1 || bad2) {
            err += 1;
        }
        if ((x as i32) == 127) {
            break;
        }
        x = (((x as i32) + 1) as c_schar);
    }
    return err;
}
fn main() -> i32 {
    if (sizeof(c_char) != 1) {
        return 0;
    }
    if (test_neg() != 0) {
        abort();
    }
    return 0;
}
