// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr101188.c
// tags: portable c99 needs-libc gcc-ext
// c-note: uint8_t/uint16_t typedefs spell c_uchar/c_ushort
// c-note: directly; struct S becomes S_s; the noinline/noclone
// c-note: attributes are dropped; \__builtin_abort becomes abort.
// c-note: Field access through the ptr parameter is inside
// c-note: unsafe via (*self).field.
struct S_s {
    buffer: [64]c_uchar,
    n: c_ushort,
    f2: (ptr void, ptr i32) -> void,
    a: ptr void,
    f1: (ptr void) -> c_uchar
}
var x_g: c_ushort = 0;
var called_g: c_uchar = 0;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(n: c_ushort) -> void {
    unsafe {
        x_g = n;
    }
}
fn myfn2(a: ptr void, arg: ptr i32) -> void {
    unsafe {
        called_g = 1 as c_uchar;
    }
}
fn myfn1(a: ptr void) -> c_uchar {
    return 0 as c_uchar;
}
fn testfn(self_p: ptr S_s) -> void {
    var arg: i32 = 0;
    var fp2: (ptr void, ptr i32) -> void = myfn2;
    var fp1: (ptr void) -> c_uchar = myfn1;
    var ap: ptr void = null;
    unsafe {
        foo_fn((*self_p).n);
        (*self_p).n = (*self_p).n + 1;
        fp2 = (*self_p).f2;
        fp1 = (*self_p).f1;
        ap = (*self_p).a;
    }
    fp2(ap, (&arg) as ptr i32);
    var rv: c_uchar = fp1(ap);
    unsafe {
        (*self_p).buffer[0] = rv;
    }
}
fn main() -> i32 {
    var s: S_s = S_s { buffer: [0, ..], n: 0, f2: myfn2, a: null, f1: myfn1 };
    s.f2 = myfn2;
    s.f1 = myfn1;
    testfn((&s) as ptr S_s);
    var cv: c_uchar = 0 as c_uchar;
    unsafe {
        cv = called_g;
    }
    if (cv != (1 as c_uchar)) {
        abort();
    }
    return 0;
}
