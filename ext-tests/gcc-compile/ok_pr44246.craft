// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44246.c
// tags: portable c89 needs-libc gcc-ext
// c-note: dg option -fpermissive dropped. cinclude string.h has no
// c-note: strcat declaration, so it is hand-declared in an extern
// c-note: block; strlen comes from cinclude. argv[0] is read inside
// c-note: unsafe (raw pointer indexing) before either call.
use sl = cinclude("string.h");
extern "C" {
    fn strcat(dest: ptr c_char, src: ptr const c_char) -> ptr c_char;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var a0: ptr c_char = null;
    unsafe {
        a0 = argv[0 as usize];
    }
    strcat(a0, "X");
    return sl.strlen(a0) as i32;
}
