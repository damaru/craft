// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011121-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy becomes cinclude string.h memcpy; the member
// c-note: offset expression ((unsigned int)&((struct s*)0)->b) is the
// c-note: constant 73 (18 ints = 72 bytes plus char f = 1) used as length;
// c-note: local s2 and global s1 are zero-initialized for SafeC.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S { i: [18]i32, f: c_char, b: [2]c_char }
var s1: S = S { i: [0, ..], f: 0 as c_char, b: [0 as c_char, 0 as c_char] };

fn main() -> i32 {
    var s2: S = S { i: [0, ..], f: 0 as c_char, b: [0 as c_char, 0 as c_char] };
    s2.b[0] = 100 as c_char;
    unsafe {
        cs.memcpy((&s2) as ptr void, (&s1) as ptr const void, 73 as usize);
    }
    if s2.b[0] != (100 as c_char) {
        abort();
    }
    exit(0);
    return 0;
}
