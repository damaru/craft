// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980506-2.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct becomes S; self through ptr void and the
// c-note: dereferences of ip/sp are inside unsafe.
struct S { i: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn self(p: ptr void) -> ptr void {
    return p;
}
fn f() -> i32 {
    var s: S = S { i: 0 };
    var sp: ptr S = null;
    var ip: ptr i32 = null;
    unsafe {
        ip = (&s.i) as ptr i32;
        s.i = 1;
        sp = self((&s) as ptr void) as ptr S;
        *ip = 0;
        return (*sp).i + 1;
    }
}
fn main() -> i32 {
    if (f() != 1) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
