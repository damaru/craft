// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030218-1.c
// tags: portable c89 needs-libc
// c-note: short 0xff00 conversion and long sign extension are explicit;
// c-note: global q assignment and pointer arithmetic/deref are in unsafe.
var q: ptr c_short = null;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr c_short) -> c_long {
    var b: c_long = 0;
    unsafe {
        b = (*p) as c_long;
        q = p + 1;
    }
    return b;
}
fn main() -> i32 {
    var a: c_short = 0xff00 as c_short;
    if (foo((&a) as ptr c_short) != ((0xff00 as c_short) as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
