// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-10.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the signed 1-bit field becomes a plain i32 field (only -1/0 are
// c-note: stored, both fit); the noipa attribute is dropped and
// c-note: __builtin_abort becomes abort. Field access through the pointer
// c-note: parameter is inside unsafe.

extern "C" {
    fn abort() -> void;
}
struct f_s { t: i32 }
fn g(p: ptr f_s, t: i32) -> i32 {
    var t1: i32 = 0;
    unsafe {
        if (t != 0) {
            (*p).t = -1;
        } else {
            (*p).t = 0;
        }
        t1 = (*p).t;
        if (t1 != 0) {
            return 1;
        }
    }
    return t1;
}
fn main() -> i32 {
    var a: f_s = f_s { t: 0 };
    if (g((&a) as ptr f_s, 1) == 0) {
        abort();
    }
    return 0;
}
