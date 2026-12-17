// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61682.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/c are renamed ga/gb/gc_ptr; the file-scope
// c-note: pointer c = &b is built in main; the whole main body is in
// c-note: unsafe because it dereferences pointers and writes globals;
// c-note: the |= compound assignment is sequenced through a local;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gc_ptr: ptr i32 = null;
fn main() -> i32 {
    unsafe {
        gc_ptr = (&gb) as ptr i32;
        var dp: ptr i32 = (&ga) as ptr i32;
        ga = 0;
        while (ga < 12) {
            var bv: i32 = *gc_ptr;
            bv = bv | (*dp / 9);
            *gc_ptr = bv;
            ga += 1;
        }
        if (gb != 1) {
            abort();
        }
    }
    return 0;
}
