// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011024-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __SIZE_TYPE__ maps to usize; the pure attribute is dropped;
// c-note: memcpy/strcmp/strlen come from cinclude string.h; string literals
// c-note: are named str constants passed via raw_ptr inside unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
const abc: str = "abc";
const abcdefgh: str = "abcdefgh";
var buf: [50]c_char = [0 as c_char, ..];

fn foo() -> void {
    unsafe {
        if cs.memcpy((&buf[0]) as ptr void, raw_ptr(abc) as ptr const void, 4 as usize) != ((&buf[0]) as ptr void) {
            abort();
        }
        if cs.strcmp((&buf[0]) as ptr const c_char, raw_ptr(abc) as ptr const c_char) != (0 as c_int) {
            abort();
        }
        cs.memcpy((&buf[0]) as ptr void, raw_ptr(abcdefgh) as ptr const void, cs.strlen(raw_ptr(abcdefgh) as ptr const c_char) + (1 as usize));
    }
}

fn main() -> i32 {
    foo();
    return 0;
}
