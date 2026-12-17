// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dblbug.c
// tags: portable c89
// c-note: K&R definition normalised. The int array length
// c-note: sizeof(double) / sizeof(int) is 2, spelled [2]i32. The
// c-note: typedef struct {...} *rtx becomes struct rtx_s plus a
// c-note: type alias. foo is implicitly declared in C and becomes an
// c-note: extern "C" declaration. &(r->zzzz) is formed inside unsafe
// c-note: from the (null) r pointer. The C function falls off the
// c-note: end; return r added. The dg line is dropped.
union real_extract {
    d: f64,
    i: [2]i32
}
struct rtx_s {
    zzzz: i32
}
type rtx = ptr rtx_s;
extern "C" {
    fn foo(p: ptr i32, u: ptr real_extract) -> i32;
}
fn immed_real_const_1(d: f64) -> rtx {
    var u: real_extract = real_extract { };
    var r: rtx = null;
    var zp: ptr i32 = null;
    var up: ptr real_extract = null;
    u.d = d;
    unsafe {
        zp = (&(*r).zzzz) as ptr i32;
        up = (&u) as ptr real_extract;
    }
    foo(zp, up);
    return r;
}
