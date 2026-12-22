// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79043.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the always_inline/optimize attribute is dropped; the file-scope
// c-note: pointers to the var global val are built inside unsafe in main
// c-note: (item-level borrowing of a var global is E401); the C main
// c-note: falls off the end, so an explicit return 0 is added.
var val: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn typepun(p: ptr f32) -> void {
    var q: ptr f32 = p;
    unsafe {
        *q = 0.0;
    }
}
fn main() -> i32 {
    unsafe {
        var ptrv: ptr i32 = (&val) as ptr i32;
        var ptr2: ptr f32 = (&val) as ptr f32;
        *ptrv = 1;
        typepun(ptr2);
        if (*ptrv != 0) {
            abort();
        }
    }
    return 0;
}
