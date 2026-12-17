// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020701-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ size_t is usize; _v becomes a zero-initialised
// c-note: var global read inside unsafe; __builtin_memcpy is memcpy;
// c-note: enum members are qualified (t1.B); the (_v + 1) table walks and
// c-note: all pointer dereferences are inside unsafe.
enum t1 {
    A,
    B,
    C,
}
var _v: [1]c_char = [0];
extern "C" {
    fn f1(p: ptr void) -> void;
    fn f2(s: ptr const c_char) -> ptr c_char;
    fn atoi(s: ptr const c_char) -> c_int;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn f(p1: ptr const c_char, p2: ptr const c_char, p3: c_char) -> t1 {
    var v1: ptr c_char = null;
    var v2: ptr c_char = null;
    var a: ptr c_char = null;
    var v4: ptr c_char = null;
    var v5: ptr c_char = null;
    var e: ptr c_char = null;
    var v3: ptr c_char = null;
    var v6: ptr c_char = null;
    var r: t1 = t1.C;
    v1 = f2(p2);
    v4 = f2(p1);
    v2 = v1;
    a = v2;
    v5 = v4;
    e = v5;
    memcpy((&e) as ptr void, (&e) as ptr const void, sizeof(ptr c_char));
    v3 = strchr(v2, 44);
    v6 = strchr(v5, 44);
    var base: ptr const c_char = null;
    unsafe {
        base = ((&_v[0]) as ptr const c_char) + 1;
    }
    unsafe {
        while (true) {
            var ch: c_char = *a;
            var cv: c_char = base[(ch as c_uchar) as usize];
            var masked: c_uchar = (cv as c_uchar) & (4 as c_uchar);
            if (masked == (0 as c_uchar)) {
                break;
            }
            a = a + 1;
        }
    }
    unsafe {
        while (true) {
            var ch: c_char = *e;
            var cv: c_char = base[(ch as c_uchar) as usize];
            var masked: c_uchar = (cv as c_uchar) & (4 as c_uchar);
            if (masked == (0 as c_uchar)) {
                break;
            }
            e = e + 1;
        }
    }
    if (a == v3 && e == v6) {
        if (p3 != (0 as c_char)) {
            var av: c_int = atoi(v5 as ptr const c_char);
            var bv: c_int = atoi(v2 as ptr const c_char);
            if (av < bv) {
                r = t1.B;
            } else {
                r = t1.A;
            }
        } else {
            var av: c_int = atoi(v5 as ptr const c_char);
            var bv: c_int = atoi(v2 as ptr const c_char);
            if (av > bv) {
                r = t1.B;
            } else {
                r = t1.A;
            }
        }
        unsafe {
            a = a + 1;
            e = e + 1;
        }
        v2 = a;
        v5 = e;
        v3 = strchr(v2, 44);
        v6 = strchr(v5, 44);
        unsafe {
            while (true) {
                var ch: c_char = *a;
                var cv: c_char = base[(ch as c_uchar) as usize];
                var masked: c_uchar = (cv as c_uchar) & (4 as c_uchar);
                if (masked == (0 as c_uchar)) {
                    break;
                }
                a = a + 1;
            }
        }
        unsafe {
            while (true) {
                var ch: c_char = *e;
                var cv: c_char = base[(ch as c_uchar) as usize];
                var masked: c_uchar = (cv as c_uchar) & (4 as c_uchar);
                if (masked == (0 as c_uchar)) {
                    break;
                }
                e = e + 1;
            }
        }
        if (a == v3 && e == v6) {
            if (r == t1.B) {
                r = t1.B;
            } else if (p3 != (0 as c_char)) {
                var av: c_int = atoi(v5 as ptr const c_char);
                var bv: c_int = atoi(v2 as ptr const c_char);
                if (av < bv) {
                    r = t1.B;
                } else {
                    r = t1.A;
                }
            } else {
                var av: c_int = atoi(v5 as ptr const c_char);
                var bv: c_int = atoi(v2 as ptr const c_char);
                if (av > bv) {
                    r = t1.B;
                } else {
                    r = t1.A;
                }
            }
        } else {
            r = t1.C;
        }
    }
    unsafe {
        f1(v1 as ptr void);
        f1(v4 as ptr void);
    }
    return r;
}
