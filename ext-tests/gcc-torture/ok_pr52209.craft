// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr52209.c
// tags: portable c89 needs-libc
// c-note: the 1-bit signed bit-field f2 is rewritten as a plain i32
// c-note: field (the test only reads its zero-initialized value; no
// c-note: layout or sizeof is observed). globals c/b are renamed
// c-note: gc0/gb and accessed inside unsafe.
struct S0_s { f2: i32 }
var gc0: S0_s = S0_s { f2: 0 };
var gb: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        gb = -1 ^ gc0.f2;
    }
    var bv: i32 = 0;
    unsafe {
        bv = gb;
    }
    if (bv != -1) {
        abort();
    }
    return 0;
}
