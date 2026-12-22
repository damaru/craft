// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28778.c
// tags: portable c99 needs-libc
// c-note: GLint (long) is a type alias to c_long. The (GLint *) and
// c-note: (int *) pointer casts between distinct pointer types are
// c-note: done inside unsafe blocks.
extern "C" {
    fn abort() -> void;
}
type GLint = c_long;
fn find(alistp: ptr const i32) -> void {
    var blist: ptr const i32 = null;
    var list: [32]i32 = [0, ..];
    if (alistp != null) {
        blist = alistp;
    } else {
        list[3] = 42;
        blist = (&list[0]) as ptr const i32;
    }
    var bp: ptr const GLint = null;
    unsafe {
        bp = blist as ptr const GLint;
    }
    aglChoosePixelFormat(bp);
}
fn aglChoosePixelFormat(a: ptr const GLint) -> void {
    var b: ptr i32 = null;
    unsafe {
        b = a as ptr i32;
        if (b[3] != 42) {
            abort();
        }
    }
}
fn main() -> i32 {
    find(null);
    return 0;
}
