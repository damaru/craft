// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/func-ptr-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope function pointer fp is initialised with f
// c-note: directly instead of being assigned in main; float maps to f32.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: f32) -> f64 {
    var r: f64 = a as f64;
    return r;
}
var fp: (f32) -> f64 = f;
fn main() -> i32 {
    var v: f64 = 0.0;
    unsafe {
        v = fp(1.0 as f32);
    }
    if (v != 1.0) {
        abort();
    }
    exit(0);
    return 0;
}
