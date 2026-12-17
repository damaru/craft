// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021120-2.c
// tags: portable c89 needs-libc
// c-note: global g1/g2 read/write are inside unsafe; int condition x is
// c-note: written x != 0.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
var g1: i32 = 0;
var g2: i32 = 0;
fn foo(x: i32) -> void {
    var y: i32 = 0;
    if (x != 0) {
        y = 793;
    } else {
        y = 793;
    }
    unsafe {
        g1 = 7930 / y;
        g2 = 7930 / x;
    }
}
fn main() -> i32 {
    foo(793);
    unsafe {
        if (g1 != 10 || g2 != 10) {
            abort();
        }
    }
    exit(0);
    return 0;
}
