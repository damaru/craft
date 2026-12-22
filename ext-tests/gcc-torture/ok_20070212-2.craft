// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070212-2.c
// tags: portable c89 needs-libc
// c-note: i1 is a var parameter because the C code assigns to it; taking
// c-note: the addresses of the parameters and the dereference read are
// c-note: inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn f(k: i32, var i1: i32, j1: i32) -> i32 {
    var f1: ptr i32 = null;
    unsafe {
        if (k != 0) {
            f1 = (&i1) as ptr i32;
        } else {
            f1 = (&j1) as ptr i32;
        }
        i1 = 0;
        return *f1;
    }
}
fn main() -> i32 {
    if (f(1, 1, 2) != 0) {
        abort();
    }
    return 0;
}
