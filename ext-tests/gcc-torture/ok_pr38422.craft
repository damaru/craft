// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38422.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the 30-bit bit-field (sizeof(int)*__CHAR_BIT__-2) is
// c-note: rewritten as a plain i32 field; the only values stored are
// c-note: 24 and 48, which fit, so the truncation is not observable.
// c-note: Global reads/writes are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S_s {
    s: i32
}
var s_g: S_s = S_s { s: 0 };
fn foo() -> void {
    unsafe {
        s_g.s = s_g.s * 2;
    }
}
fn main() -> i32 {
    unsafe {
        s_g.s = 24;
    }
    foo();
    var v: i32 = 0;
    unsafe {
        v = s_g.s;
    }
    if (v != 48) {
        abort();
    }
    return 0;
}
