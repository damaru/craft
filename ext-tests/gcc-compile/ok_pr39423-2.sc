// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39423-2.c
// tags: portable c89
// c-note: foo00 is declared in an extern block; the bare 0 arguments
// c-note: are typed null ptr void locals. The uint16_t-pointer-punned
// c-note: accesses on D (index 0/1 selects w/h) are kept as pointer
// c-note: casts inside unsafe. The for loops are while loops with
// c-note: updates sequenced at the end, including a re-evaluated
// c-note: t < cl condition. cl/rs/t are null initialised.
type uint16_t = c_ushort;
struct P {
    x: c_short,
    y: c_short
}
struct D {
    w: uint16_t,
    h: uint16_t
}
struct A {
    p: P,
    s: D
}
struct W {
    f: uint16_t
}
struct T {
    w: ptr void,
    s: D
}
extern "C" {
    fn foo00(a: ptr void, b: ptr void) -> ptr void;
}
fn foo01(w: ptr W) -> void {
    var it: ptr void = null;
    var c: uint16_t = 0;
    var i: uint16_t = 0;
    var cl: ptr T = null;
    var rs: ptr T = null;
    var t: ptr T = null;
    var rh: uint16_t = 0;
    var v: uint16_t = 0;
    var wv: ptr void = null;
    var nv: ptr void = null;
    var fv: uint16_t = 0;
    unsafe {
        fv = (*w).f;
        wv = w as ptr void;
    }
    v = if ((fv & (32768 as uint16_t)) == (0 as uint16_t)) { 1 as uint16_t } else { 0 as uint16_t };
    var a: A = A {};
    unsafe {
        it = foo00(wv, nv);
    }
    while (it != null) {
        unsafe {
            it = foo00(wv, it);
        }
        c += 1;
    }
    unsafe {
        it = foo00(wv, nv);
    }
    i = 0;
    while (i <= c) {
        if (i != (0 as uint16_t)) {
            t = rs;
            var lt: bool = false;
            unsafe {
                lt = t < cl;
            }
            while (lt) {
                var idx: usize = if (v == (0 as uint16_t)) { 1 as usize } else { 0 as usize };
                unsafe {
                    var base: ptr uint16_t = (&(*t).s) as ptr D as ptr uint16_t;
                    var pp: ptr uint16_t = base + idx;
                    *pp = rh;
                    t = t + 1;
                    lt = t < cl;
                }
            }
        }
        var cur: uint16_t = 0;
        var idx2: usize = if (v == (0 as uint16_t)) { 1 as usize } else { 0 as usize };
        unsafe {
            var base2: ptr uint16_t = (&a.s) as ptr D as ptr uint16_t;
            var pp2: ptr uint16_t = base2 + idx2;
            cur = *pp2;
        }
        if (rh <= cur) {
            rh = cur;
        }
        unsafe {
            it = foo00(wv, it);
        }
        i += 1;
        unsafe {
            cl = cl + 1;
        }
    }
}
