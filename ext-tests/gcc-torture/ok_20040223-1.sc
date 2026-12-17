// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040223-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: alloca(100) has no SafeC equivalent, so the buffer is a local
// c-note: [100]c_char array in main and strcpy (string.h) fills it before
// c-note: a() is called, inside unsafe; -fpermissive dropped.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
const lit: str = "abc";
fn a(x: ptr c_char, y: i32) -> void {
    if (y != 1234) {
        abort();
    }
}
fn main() -> i32 {
    var buf: [100]c_char = [0 as c_char, ..];
    unsafe {
        a(cs.strcpy((&buf[0]) as ptr c_char, raw_ptr(lit) as ptr const c_char), 1234);
    }
    return 0;
}
