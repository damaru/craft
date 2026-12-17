// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030904-1.c
// tags: portable c89
// c-note: the anonymous struct b4 becomes the named struct B_b4;
// c-note: struct tags A/B/C become A_s/B_s/C_s; field reads
// c-note: through pointers are sequenced into locals in unsafe;
// c-note: comma expressions become separate statements; the
// c-note: ternaries are sequenced through locals (the pure
// c-note: reciprocal expression is computed once); x fields are
// c-note: reloaded after fn2, which receives x as ptr void.
struct A_s {
    a1: c_long,
    a2: ptr f64
}
struct B_b4 {
    d1: i32,
    d2: f64
}
struct B_s {
    b1: ptr void,
    b2: f64,
    b3: f64,
    b4: B_b4
}
struct C_s {
    c1: ptr A_s,
    c2: ptr void
}
extern "C" {
    fn fn1(f: ptr A_s, x: f64) -> c_long;
    fn fn2(p: ptr void, s: ptr const c_char) -> void;
    fn fn3(x: f64) -> f64;
    fn fn4(x: f64) -> f64;
    fn fn5(p: ptr void, x: f64, y: f64) -> i32;
}
fn foo(x: ptr B_s) -> i32 {
    var e: ptr C_s = null;
    var f: ptr A_s = null;
    var b2v: f64 = 0.0;
    var b3v: f64 = 0.0;
    unsafe {
        e = ((*x).b1) as ptr C_s;
        f = (*e).c1;
        b2v = (*x).b2;
        b3v = (*x).b3;
    }
    var g: c_long = 0;
    var h: c_long = 0;
    var iv: c_long = 0;
    var j: ptr f64 = null;
    var k: f64 = 0.0;
    g = fn1(f, 0.5 * (b2v + b3v));
    h = g + 1;
    unsafe {
        iv = (*f).a1;
        j = (*f).a2;
        k = (*x).b4.d2;
    }
    var xv: ptr void = null;
    unsafe {
        xv = x as ptr void;
    }
    fn2(xv, "something");
    var d1v: i32 = 0;
    unsafe {
        b2v = (*x).b2;
        b3v = (*x).b3;
        d1v = (*x).b4.d1;
    }
    if (g <= (0 as c_long)) {
        var l1: f64 = 0.0;
        unsafe {
            l1 = j[2] - j[1];
        }
        if (l1 > 0.0 && l1 <= 0.02) {
            var inv: f64 = 1.0 / l1;
            var tv: f64 = inv;
            if (inv < 25.0) {
                tv = 25.0;
            }
            if (d1v == 1) {
                k = tv;
            } else {
                k = fn3(tv);
            }
        }
    } else {
        var m2: f64 = 0.0;
        var n2: f64 = 0.0;
        var l2v: f64 = 0.0;
        unsafe {
            m2 = j[h as usize] - j[g as usize];
        }
        if (g > (1 as c_long)) {
            unsafe {
                n2 = j[g as usize] - j[(g - 1) as usize];
            }
        }
        if (h < iv) {
            unsafe {
                l2v = j[(h + 1) as usize] - j[h as usize];
            }
        }
        if (n2 > 0.02) {
            n2 = 0.0;
        }
        if (m2 > 0.02) {
            m2 = 0.0;
        }
        if (l2v > 0.02) {
            l2v = 0.0;
        }
        if (m2 < n2) {
            var o1: f64 = m2;
            m2 = n2;
            n2 = o1;
        }
        if (l2v < n2) {
            var o2: f64 = l2v;
            l2v = n2;
            n2 = o2;
        }
        if (l2v < m2) {
            var o3: f64 = l2v;
            l2v = m2;
            m2 = o3;
        }
        if (n2 != 0.0) {
            var inv2: f64 = 1.0 / m2;
            var tv2: f64 = inv2;
            if (inv2 < 25.0) {
                tv2 = 25.0;
            }
            if (d1v == 1) {
                k = tv2;
            } else {
                k = fn3(tv2);
            }
        } else if (m2 != 0.0) {
            var inv3: f64 = 2.0 / (m2 + l2v);
            var tv3: f64 = inv3;
            if (inv3 < 25.0) {
                tv3 = 25.0;
            }
            if (d1v == 1) {
                k = tv3;
            } else {
                k = fn3(tv3);
            }
        } else if (l2v != 0.0) {
            var inv4: f64 = 1.0 / l2v;
            var tv4: f64 = inv4;
            if (inv4 < 25.0) {
                tv4 = 25.0;
            }
            if (d1v == 1) {
                k = tv4;
            } else {
                k = fn3(tv4);
            }
        }
    }
    var ec2: ptr void = null;
    unsafe {
        ec2 = (*e).c2;
        b2v = (*x).b2;
        b3v = (*x).b3;
        d1v = (*x).b4.d1;
    }
    var arg5: f64 = 0.0;
    if (d1v == 1) {
        arg5 = k;
    } else {
        arg5 = fn4(k);
    }
    fn5(ec2, 0.5 * (b2v + b3v), arg5);
    return 1;
}
