// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950511-1.c
// tags: portable c89 needs-libc
// c-note: -3 stored through the pointer is 0 - 3 in c_ulonglong;
// c-note: dereferences are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var xx: c_ulonglong = 0;
    var x: ptr c_ulonglong = (&xx) as ptr c_ulonglong;
    unsafe {
        *x = (0 as c_ulonglong) - (3 as c_ulonglong);
        *x = (*x) * (*x);
    }
    unsafe {
        if (*x != (9 as c_ulonglong)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
