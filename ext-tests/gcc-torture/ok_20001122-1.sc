// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20001122-1.c
// tags: portable c89 needs-libc
// c-note: volatile is dropped (no SafeC volatile). The do-while loop is
// c-note: written as while true with a break when b == 1.0. Global a/p
// c-note: accesses are inside unsafe; uninitialised c/d/b are zeroed.
var a: f64 = 0.0;
var p: ptr f64 = null;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    var c: f64 = 0.0;
    var d: f64 = 0.0;
    var b: f64 = 0.0;
    d = 1.0;
    unsafe {
        p = (&b) as ptr f64;
    }
    while true {
        c = d;
        d = c * 0.5;
        b = 1.0 + d;
        if (b == 1.0) {
            break;
        }
    }
    unsafe {
        a = 1.0 + c;
        if (a == 1.0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
