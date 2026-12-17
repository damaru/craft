// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930614-1.c
// tags: portable c89 needs-libc
// c-note: uninitialised ty is zero-initialised (f sets it before use);
// c-note: the ternary becomes if/else; *ty is written through a local
// c-note: copy of the pointer parameter inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(typ: ptr f64) -> void {
    var ty: ptr f64 = typ;
    unsafe {
        *ty = 0.0 - 1.0;
    }
}
fn main() -> i32 {
    var foo: [6]f64 = [0.0, ..];
    var tx: f64 = 0.0;
    var ty: f64 = 0.0;
    var d: f64 = 0.0;
    f((&ty) as ptr f64);
    if (ty < 0.0) {
        ty = 0.0 - ty;
    }
    if (tx > ty) {
        d = tx;
    } else {
        d = ty;
    }
    if (ty != d) {
        abort();
    }
    exit(0);
    return 0;
}
