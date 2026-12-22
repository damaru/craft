// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000217-1.c
// tags: portable c89 needs-libc
// c-note: *a += *b - 8 is written as an i32 expression converted back to
// c-note: c_ushort; pointer dereferences are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn showbug(a: ptr c_ushort, b: ptr c_ushort) -> c_ushort {
    unsafe {
        *a = ((*a as i32) + (*b as i32) - 8) as c_ushort;
        if (*a >= (8 as c_ushort)) {
            return 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    var x: c_ushort = 0;
    var y: c_ushort = 10;
    if (showbug((&x) as ptr c_ushort, (&y) as ptr c_ushort) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
