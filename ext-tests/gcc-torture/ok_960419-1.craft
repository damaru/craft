// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960419-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameter normalized to a typed param. The global i
// c-note: is renamed i_g; taking its address is inside unsafe. The
// c-note: (void *)0 comparison becomes a null comparison sequenced
// c-note: into a 0/1 i32 for check.
var i_g: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn check(x: i32) -> void {
    if (x == 0) {
        abort();
    }
}
fn main() -> i32 {
    var p: ptr i32 = null;
    var cond: i32 = 0;
    unsafe {
        p = (&i_g) as ptr i32;
    }
    if (p != null) {
        cond = 1;
    }
    check(cond);
    exit(0);
    return 0;
}
