// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000412-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strlen is rewritten as the libc strlen (incidental
// c-note: builtin); the row pointer is built inside unsafe.
extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
}
var list: [250][64]c_char = [[0, ..], ..];
fn f(idx: i32) -> i32 {
    var p: ptr const c_char = null;
    unsafe {
        p = (&list[idx as usize][0]) as ptr const c_char;
    }
    return strlen(p) as i32;
}
