// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61517.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/c/d are renamed ga/gb/gc_ptr/gd, the whole main
// c-note: body is in unsafe, and the file-scope pointer c = &a is
// c-note: built inside that unsafe block; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gc_ptr: ptr i32 = null;
var gd: c_ushort = 0;
fn main() -> i32 {
    unsafe {
        gc_ptr = (&ga) as ptr i32;
        var e: c_uint = ga as c_uint;
        var cp: ptr i32 = gc_ptr;
        *cp = 1;
        if (gb == 0) {
            gd = e as c_ushort;
            *cp = (((gd as c_uint) | e) as i32);
        }
        if (ga != 0) {
            abort();
        }
    }
    return 0;
}
