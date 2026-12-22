// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/940122-1.c
// tags: portable c89 needs-libc
// c-note: !!a / !!b become (a != null) as i32 comparisons; reading the
// c-note: var globals a and b is inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: ptr c_char = null;
var b: ptr c_char = null;
fn g(x: i32) -> void {
    var _x: i32 = x;
    unsafe {
        var va: i32 = (a != null) as i32;
        var vb: i32 = (b != null) as i32;
        if (va != vb) {
            abort();
        }
    }
}
fn f(x: i32) -> void {
    g(x * x);
}
fn main() -> i32 {
    f(100);
    exit(0);
    return 0;
}
