// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011109-1.c
// tags: portable c89
// c-note: the function-pointer globals foo/bar become var globals read
// c-note: inside unsafe; baz is an extern "C" declaration. The struct U
// c-note: typedef inside die is lifted to file scope. All field access
// c-note: through o/u/t/v and pointer arithmetic is inside unsafe;
// c-note: *v++ is sequenced as read then step.
struct S_s {
    x: [4]c_short
}
struct T_s {
    a: c_uint,
    b: c_uint,
    c: c_uint,
    d: ptr S_s
}
struct U_s {
    a: c_uint,
    b: c_uint,
    e: c_uint,
    f: f64,
    g: f64
}
var foo_g: (ptr T_s, i32, i32, i32, i32) -> ptr S_s = null;
var bar_g: (ptr const T_s) -> ptr c_ushort = null;
extern "C" {
    fn baz(t: ptr T_s, v: i32) -> c_ushort;
}
fn die() -> ptr T_s {
    var h: [8]c_char = [0, ..];
    var i_arr: [2053]c_char = [0, ..];
    var j_arr: [2053]c_char = [0, ..];
    var k: f64 = 0.0;
    var l: f64 = 0.0;
    var m: f64 = 0.0;
    var n: U_s = U_s {};
    var o: ptr T_s = null;
    var p: c_ushort = 0;
    var q: i32 = 0;
    var r: i32 = 0;
    var s: c_long = 0;
    var t: ptr c_ushort = null;
    var u: ptr S_s = null;
    var v: ptr c_uchar = null;
    var w: ptr c_uchar = null;
    var x: c_uint = 0;
    var oc: c_uint = 0;
    var ob: i32 = 0;
    var oa: i32 = 0;
    var lim: i32 = 0;
    var foofn: (ptr T_s, i32, i32, i32, i32) -> ptr S_s = null;
    var barfn: (ptr const T_s) -> ptr c_ushort = null;
    while (x < n.e) {
        l = 1.0;
        if (n.g - n.f <= 1.0) {
            unsafe {
                oc = (*o).c;
            }
            var t1: i32 = (1 << (oc as i32)) - 1;
            l = (t1 as f64) / (n.g - n.f);
        }
        v = w;
        unsafe {
            ob = (*o).b as i32;
        }
        r = ob - 1;
        while (r >= 0) {
            unsafe {
                foofn = foo_g;
                barfn = bar_g;
                oa = (*o).a as i32;
            }
            u = foofn(o, 0, r, oa, 1);
            if (u == null) {
                break;
            }
            t = barfn(o);
            q = 0;
            while (q < oa) {
                var vv: c_uchar = 0;
                unsafe {
                    vv = v[0];
                    h[0] = vv as c_char;
                    s = vv as c_long;
                    v = v + 1;
                    oc = (*o).c;
                }
                k = s as f64;
                m = l * k;
                lim = (1 << (oc as i32)) - 1;
                if (m < 0.0) {
                    p = 0;
                } else if (m > (lim as f64)) {
                    p = lim as c_ushort;
                } else {
                    p = (m + 0.5) as c_ushort;
                }
                p = baz(o, p as i32);
                unsafe {
                    t[q as usize] = p;
                    (*u) = (*o).d[p as usize];
                    u = u + 1;
                }
                q += 1;
            }
            r -= 1;
        }
        x += 1;
    }
    return o;
}
