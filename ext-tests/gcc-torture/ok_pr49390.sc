// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49390.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
// c-note: the anonymous union is named Un_u; globals a/b/u/v are renamed
// c-note: a_g/b_g/u_g/vg. volatile on v is dropped. The empty asm in main
// c-note: is a barrier only (c stays null as initialized) and is dropped.
// c-note: test is renamed test_fn (test is reserved in SafeC).
// c-note: __builtin_offsetof(struct V, v2) is 4 (struct U is two
// c-note: unsigned shorts) and is written as the literal 4.
// c-note: casts of b to struct U * are done on a local pointer inside
// c-note: unsafe; all global reads/writes are inside unsafe.
struct S_s { s1: c_uint, s2: c_uint }
struct T_s { t1: c_uint, t2: S_s }
struct U_s { u1: c_ushort, u2: c_ushort }
struct V_s { v1: U_s, v2: T_s }
union Un_u { b: [64]c_char, v: V_s }
var a_g: S_s = S_s { s1: 0, s2: 0 };
var b_g: ptr c_char = null;
var u_g: Un_u = Un_u { b: [0 as c_char, ..] };
var vg: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: ptr void, z: c_uint, w: c_uint) -> void {
    unsafe {
        if (x != 4 || y != ((&u_g.v.v2) as ptr void)) {
            abort();
        }
        vg = (z + w) as i32;
        vg = 16384;
    }
}
fn bar_fn(x: S_s) -> void {
    unsafe {
        vg = x.s1 as i32;
        vg = x.s2 as i32;
    }
}
fn baz(x: ptr S_s) -> i32 {
    unsafe {
        vg = (*x).s1 as i32;
        vg = (*x).s2 as i32;
        vg = 0;
        return vg + 1;
    }
}
fn test_fn(c_in: ptr S_s) -> void {
    var c: ptr S_s = c_in;
    var e: S_s = S_s { s1: 0, s2: 0 };
    var f: c_uint = 0 as c_uint;
    var g: c_uint = 0 as c_uint;
    var d: ptr T_s = null;
    unsafe {
        e = a_g;
    }
    if (c == null) {
        unsafe {
            c = (&e) as ptr S_s;
        }
    } else {
        var s2v: c_uint = 0 as c_uint;
        unsafe {
            s2v = (*c).s2;
        }
        if ((s2v % (8192 as c_uint)) <= (15 as c_uint) || ((8192 as c_uint) - (s2v % (8192 as c_uint))) <= (31 as c_uint)) {
            var s1v: c_uint = 0 as c_uint;
            unsafe {
                s1v = (*c).s1;
            }
            foo(1, null, s1v, s2v);
        }
    }
    var bazr: i32 = baz(c);
    if (bazr == 0) {
        return;
    }
    var u2v: c_ushort = 0 as c_ushort;
    unsafe {
        var up: ptr U_s = b_g as ptr U_s;
        u2v = (*up).u2;
    }
    if ((u2v & (2 as c_ushort)) != (0 as c_ushort)) {
        g = 32 as c_uint;
    } else {
        g = 4 as c_uint;
    }
    unsafe {
        f = (*c).s2 % (8192 as c_uint);
    }
    if (f == (0 as c_uint)) {
        unsafe {
            e.s2 = e.s2 + g;
        }
        f = g;
    } else if (f < g) {
        var s1w: c_uint = 0 as c_uint;
        var s2w: c_uint = 0 as c_uint;
        unsafe {
            s1w = (*c).s1;
            s2w = (*c).s2;
        }
        foo(2, null, s1w, s2w);
        return;
    }
    if (((u2v & (1 as c_ushort)) != (0 as c_ushort)) && f == g) {
        var cv: S_s = S_s { s1: 0, s2: 0 };
        unsafe {
            cv = *c;
        }
        bar_fn(cv);
        var s1x: c_uint = 0 as c_uint;
        var s2x: c_uint = 0 as c_uint;
        unsafe {
            s1x = (*c).s1;
            s2x = (*c).s2;
        }
        foo(3, null, s1x, s2x);
        return;
    }
    unsafe {
        var bp: ptr c_char = b_g;
        var off: c_uint = (*c).s2 % (8192 as c_uint);
        d = (bp + (off as usize)) as ptr T_s;
        if ((*d).t2.s1 >= (*c).s1 && ((*d).t2.s1 != (*c).s1 || (*d).t2.s2 >= (*c).s2)) {
            foo(4, d as ptr void, (*c).s1, (*c).s2);
        }
    }
}
fn main() -> i32 {
    var c: ptr S_s = null;
    unsafe {
        u_g.v.v2.t2.s1 = 8192 as c_uint;
        b_g = (&u_g.b[0]) as ptr c_char;
    }
    test_fn(c);
    var vv: i32 = 0;
    unsafe {
        vv = vg;
    }
    if (vv != 16384) {
        abort();
    }
    return 0;
}
