// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42025-2.c
// tags: portable c89
// c-note: the anonymous union member gets the name Au. get_stuff and
// c-note: use_stuff are declaration-only extern "C" fns. Union field
// c-note: accesses on the by-value parameter p are inside unsafe.
struct Ptr_s {
    p: ptr void
}
type Ptr = Ptr_s;
union Au {
    p: Ptr,
    q: ptr c_char
}
struct A {
    i: i32,
    u: Au
}
extern "C" {
    fn get_stuff() -> Ptr;
    fn use_stuff(q: ptr c_char) -> void;
}
fn foo(var p: A, q: ptr c_char) -> void {
    var iv: i32 = 0;
    unsafe {
        iv = p.i;
    }
    if (iv != 0) {
        unsafe {
            p.u.p = get_stuff();
        }
    } else {
        unsafe {
            p.u.q = q;
        }
    }
    var qv: ptr c_char = null;
    unsafe {
        qv = p.u.q;
    }
    use_stuff(qv);
}
fn bar(p: ptr A, q: ptr c_char) -> void {
    unsafe {
        var pv: A = *p;
        foo(pv, q);
    }
}
