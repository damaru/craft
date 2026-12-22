// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/951115-1.c
// tags: portable c89 needs-libc
// c-note: the global named var is renamed var_g (var is reserved);
// c-note: reading and writing the var global is inside unsafe.
var var_g: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g() -> void {
    unsafe {
        var_g = 1;
    }
}
fn f() -> void {
    var f2: i32 = 0;
    if (f2 == 0) {
    }
    g();
}
fn main() -> i32 {
    var v: i32 = 0;
    f();
    unsafe {
        v = var_g;
    }
    if (v != 1) {
        abort();
    }
    exit(0);
    return 0;
}
