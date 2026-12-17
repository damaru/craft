// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41317.c
// tags: portable c89 needs-libc gcc-ext
// c-note: ((struct A *)p)->i stores through the first field, which
// c-note: sits at offset 0 in both structs; the cast between
// c-note: distinct pointer types and the store are in unsafe.
// c-note: static is dropped (single file).
extern "C" {
    fn abort() -> void;
}
struct A_s {
    i: i32
}
struct B_s {
    a: A_s,
    j: i32
}
fn foo(p: ptr B_s) -> void {
    var pp: ptr B_s = p;
    var ap: ptr A_s = null;
    unsafe {
        ap = pp as ptr A_s;
        (*ap).i = 1;
    }
}
fn main() -> i32 {
    var a: A_s = A_s { i: 0 };
    var bp: ptr B_s = null;
    unsafe {
        bp = (&a) as ptr B_s;
    }
    foo(bp);
    if (a.i != 1) {
        abort();
    }
    return 0;
}
