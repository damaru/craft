// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071011-1.c
// tags: portable c89 needs-libc
// c-note: the dereferences of the ptr parameter go through a local copy
// c-note: pp (a ptr parameter cannot be a dereference assignment target);
// c-note: all dereference work is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr i32) -> void {
    var pp: ptr i32 = p;
    var x: i32 = 0;
    var y: i32 = 0;
    unsafe {
        x = *pp;
        *pp = 0;
        y = *pp;
        if (x == y) {
            abort();
        }
    }
}
fn main() -> i32 {
    var a: i32 = 1;
    foo((&a) as ptr i32);
    return 0;
}
