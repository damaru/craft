// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82524.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; the (unsigned char)~0/sizeof guard in
// c-note: main is resolved by hand (false here); foo computes in i32
// c-note: (C promotion) then casts back to c_uchar; pointer and union
// c-note: field accesses are in unsafe via (*p).field.
struct S { b: c_uchar, g: c_uchar, r: c_uchar, a: c_uchar }
union U { c: S, v: c_uint }
extern "C" {
    fn abort() -> void;
}
fn foo(a: c_uchar, b: c_uchar) -> c_uchar {
    var t: i32 = (((a as i32) + 1) * (b as i32)) >> 8;
    return t as c_uchar;
}
fn bar(x: ptr U, y: ptr U) -> c_uint {
    var z: U = U { c: S { b: 0 as c_uchar, g: 0 as c_uchar, r: 0 as c_uchar, a: 0 as c_uchar } };
    unsafe {
        var v: c_uchar = (*x).c.a;
        var warg: c_uchar = (((255 as i32) - (v as i32)) as c_uchar);
        var w: c_uchar = foo((*y).c.a, warg);
        z.c.r = (((foo((*x).c.r, v) as i32) + (foo((*y).c.r, w) as i32)) as c_uchar);
        z.c.g = (((foo((*x).c.g, v) as i32) + (foo((*y).c.g, w) as i32)) as c_uchar);
        z.c.b = (((foo((*x).c.b, v) as i32) + (foo((*y).c.b, w) as i32)) as c_uchar);
        z.c.a = 0 as c_uchar;
        return z.v;
    }
}
fn main() -> i32 {
    var a: U = U { c: S { b: 0 as c_uchar, g: 0 as c_uchar, r: 0 as c_uchar, a: 0 as c_uchar } };
    var b: U = U { c: S { b: 0 as c_uchar, g: 0 as c_uchar, r: 0 as c_uchar, a: 0 as c_uchar } };
    var c: U = U { c: S { b: 0 as c_uchar, g: 0 as c_uchar, r: 0 as c_uchar, a: 0 as c_uchar } };
    unsafe {
        a.c = S { b: 255 as c_uchar, g: 255 as c_uchar, r: 255 as c_uchar, a: 0 as c_uchar };
        b.c = S { b: 255 as c_uchar, g: 255 as c_uchar, r: 255 as c_uchar, a: 255 as c_uchar };
        c.v = bar((&a) as ptr U, (&b) as ptr U);
        if (c.c.b != 255 as c_uchar || c.c.g != 255 as c_uchar || c.c.r != 255 as c_uchar || c.c.a != 0 as c_uchar) {
            abort();
        }
    }
    return 0;
}
