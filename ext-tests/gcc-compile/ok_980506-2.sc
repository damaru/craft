// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980506-2.c
// tags: portable c99 gcc-ext
// c-note: the OP macro defaults to * and is applied as x * x. The
// c-note: __mode__(__SI__) typedefs become plain i32/c_uint aliases
// c-note: under non-conflicting names. 0x80000000 is composed as
// c-note: min i32 because the literal exceeds i32 max (E313). Union
// c-note: word/value accesses are inside unsafe. x is a var
// c-note: parameter because the body reassigns it through the union.
union ieee_float_shape_type {
    value: f32,
    word: c_uint
}
fn __nextafterf(var x: f32, y: f32) -> f32 {
    var hx: i32 = 0;
    var hy: i32 = 0;
    var ix: i32 = 0;
    var iy: i32 = 0;
    var sign_bit: i32 = (0 - 2147483647) - 1;
    var gf_u: ieee_float_shape_type = ieee_float_shape_type { value: 0.0, word: 0 };
    gf_u.value = x;
    unsafe {
        hx = gf_u.word as i32;
    }
    gf_u.value = y;
    unsafe {
        hy = gf_u.word as i32;
    }
    ix = hx & 2147483647;
    iy = hy & 2147483647;
    if ((ix > 2139095040) || (iy > 2139095040)) {
        return x + y;
    }
    if (x == y) {
        return x;
    }
    if (ix == 0) {
        var sf_u: ieee_float_shape_type = ieee_float_shape_type { value: 0.0, word: 0 };
        sf_u.word = ((hy & sign_bit) | 1) as c_uint;
        unsafe {
            x = sf_u.value;
        }
        var yy: f32 = x * x;
        if (yy == x) {
            return yy;
        } else {
            return x;
        }
    }
    if (hx >= 0) {
        if (hx > hy) {
            hx = hx - 1;
        } else {
            hx = hx + 1;
        }
    } else {
        if ((hy >= 0) || (hx > hy)) {
            hx = hx - 1;
        } else {
            hx = hx + 1;
        }
    }
    var hym: i32 = hx & 2139095040;
    if (hym >= 2139095040) {
        return x + x;
    }
    if (hym < 8388608) {
        var y2: f32 = x * x;
        if (y2 != x) {
            var sf2: ieee_float_shape_type = ieee_float_shape_type { value: 0.0, word: 0 };
            sf2.word = hx as c_uint;
            unsafe {
                y2 = sf2.value;
            }
            return y2;
        }
    }
    var sf3: ieee_float_shape_type = ieee_float_shape_type { value: 0.0, word: 0 };
    sf3.word = hx as c_uint;
    unsafe {
        x = sf3.value;
    }
    return x;
}
