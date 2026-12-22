// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103209.c
// tags: portable c99 needs-libc gcc-ext
// c-note: int32_t/int64_t/int16_t spell i32/c_longlong/c_short
// c-note: and the uint types the c_* spellings. The const pointer
// c-note: qualifiers are dropped. The global pointer chain
// c-note: d/e/f/g is built in main in unsafe (item-level
// c-note: borrowing of a var global is E401); the globals are
// c-note: var globals accessed in unsafe. Functions are ordered
// c-note: k, j, h, l (no forward declarations).
var a_arr: [6]i32 = [0, ..];
var b_g: c_longlong = 0 as c_longlong;
var c_ptr: ptr i32 = null;
var d_ptr: ptr ptr i32 = null;
var e_ptr: ptr c_longlong = null;
var f_ptr: ptr ptr ptr i32 = null;
var g_ptr: ptr ptr ptr ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn k_fn(x1: c_schar, x2: ptr const i32, x3: c_longlong) -> c_uint {
    unsafe {
        *e_ptr = 3 as c_longlong;
    }
    return 0 as c_uint;
}
fn j_fn(x1: c_uint, r: ptr i32) -> c_short {
    unsafe {
        **f_ptr = r;
    }
    return 0 as c_short;
}
fn h_fn(x1: c_uint, x2: i32) -> ptr i32 {
    var v: ptr i32 = null;
    unsafe {
        v = ***g_ptr;
    }
    return v;
}
fn l_fn() -> i32 {
    var m: ptr i32 = null;
    unsafe {
        m = (&a_arr[3]) as ptr i32;
    }
    var n: i32 = 0;
    var o: c_schar = 0 as c_schar;
    var p_arr: [4]ptr i32 = [null, null, null, null];
    unsafe {
        p_arr[0] = (&n) as ptr i32;
        p_arr[1] = (&n) as ptr i32;
        p_arr[2] = (&n) as ptr i32;
        p_arr[3] = (&n) as ptr i32;
    }
    var q: [6][1][2]i32 = [[[0, 0]], ..];
    for (o = 0 as c_schar; o <= (1 as c_schar); o = 6 as c_schar) {
        var hv: ptr i32 = h_fn((j_fn(k_fn(3 as c_schar, null, q[2][0][0] as c_longlong), (&n) as ptr i32) as c_uint), n);
        if (hv == p_arr[3]) {
            var ev: c_longlong = 0 as c_longlong;
            unsafe {
                ev = *e_ptr;
                *m = ev as i32;
            }
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        d_ptr = (&c_ptr) as ptr ptr i32;
        e_ptr = (&b_g) as ptr c_longlong;
        f_ptr = (&d_ptr) as ptr ptr ptr i32;
        g_ptr = (&f_ptr) as ptr ptr ptr ptr i32;
    }
    var dummy_l: i32 = l_fn();
    var i: i32 = 0;
    for (i = 0; i < 6; i += 1) {
        if (i == 3) {
            var av: i32 = 0;
            unsafe {
                av = a_arr[i];
            }
            if (av != 3) {
                abort();
            }
        }
    }
    return 0;
}
