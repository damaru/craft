// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080506-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __restrict dropped; noinline dropped. ptr parameters are copied to
// c-note: locals because a ptr parameter cannot be a dereference target.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr ptr i32, q: ptr ptr i32) -> void {
    var pp: ptr ptr i32 = p;
    var qq: ptr ptr i32 = q;
    unsafe {
        *pp[0] = 1;
        *qq[0] = 2;
        if (*pp[0] != 2) {
            abort();
        }
    }
    return;
}
fn main() -> i32 {
    var a: i32 = 0;
    var p1: ptr i32 = (&a) as ptr i32;
    var p2: ptr i32 = (&a) as ptr i32;
    foo((&p1) as ptr ptr i32, (&p2) as ptr ptr i32);
    return 0;
}
