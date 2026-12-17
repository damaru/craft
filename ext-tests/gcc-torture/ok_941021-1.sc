// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941021-1.c
// tags: portable c89 needs-libc
// c-note: K&R f is normalized; the parameter pdbl is copied to a local
// c-note: pointer because C reassigns it. Borrowing/reading the var
// c-note: global glob_dbl is inside unsafe; dereference is in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var glob_dbl: f64 = 0.0;
fn f(pdbl: ptr f64, value: f64) -> void {
    var p: ptr f64 = pdbl;
    if (p == null) {
        unsafe {
            p = (&glob_dbl) as ptr f64;
        }
    }
    unsafe {
        *p = value;
    }
}
fn main() -> i32 {
    f(null, 55.1);
    unsafe {
        if (glob_dbl != 55.1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
