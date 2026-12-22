// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/alias-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the file-scope pointers &val / (float*)&val cannot borrow the
// c-note: var global at item level (E401), so both pointers are built in
// c-note: main inside unsafe; typepun takes the float pointer as a
// c-note: parameter and copies it to a local; __builtin_abort becomes
// c-note: abort; the optimize("-fno-strict-aliasing") attribute is dropped.
var val: i32 = 0;
extern "C" {
    fn abort() diverges;
}
fn typepun(p: ptr f32) -> void {
    var q: ptr f32 = p;
    unsafe {
        *q = 0.0;
    }
}
fn main() -> i32 {
    var vp_i: ptr i32 = null;
    var vp_f: ptr f32 = null;
    var v: i32 = 0;
    unsafe {
        vp_i = (&val) as ptr i32;
        vp_f = vp_i as ptr f32;
        *vp_i = 1;
    }
    typepun(vp_f);
    unsafe {
        v = *vp_i;
    }
    if (v != 0) {
        abort();
    }
    return 0;
}
