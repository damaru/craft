// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021127-1.c
// tags: portable c99 needs-libc
// c-note: reading the item-level var global a is inside unsafe.
var a: c_longlong = -1;
extern "C" {
    fn abort() diverges;
}
fn llabs(b: c_longlong) -> c_longlong {
    abort();
}
fn main() -> i32 {
    unsafe {
        if (llabs(a) != 1) {
            abort();
        }
    }
    return 0;
}
