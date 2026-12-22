// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61306-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/c are renamed ga/gb/gc_; every access is inside
// c-note: unsafe; __builtin_abort becomes abort from an extern "C" block;
// c-note: short/char values are promoted to i32 for the-or, as in C.
extern "C" {
    fn abort() -> void;
}
var ga: c_short = -1 as c_short;
var gb: i32 = 0;
var gc_: c_char = 0;
fn main() -> i32 {
    unsafe {
        gc_ = ga as c_char;
        gb = (ga as i32) | (gc_ as i32);
        if (gb != -1) {
            abort();
        }
    }
    return 0;
}
