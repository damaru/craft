// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930117-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the cast of &x to void(*)() is E314, so the pointer bytes
// c-note: are copied into the function-pointer variable with
// c-note: memcpy (from cinclude string.h) and the call goes
// c-note: through that variable, all inside unsafe. The
// c-note: unspecified parameter is implicit int and f (implicit
// c-note: int) adds a fall-off return 0.
use strh = cinclude("string.h");
fn f(x: i32) -> i32 {
    var fp: () -> void = null;
    var xp: ptr i32 = (&x) as ptr i32;
    var dst: ptr void = null;
    var src: ptr void = null;
    unsafe {
        dst = (&fp) as ptr void;
        src = xp as ptr void;
    }
    strh.memcpy(dst, src, sizeof(ptr i32));
    unsafe {
        fp();
    }
    return 0;
}
