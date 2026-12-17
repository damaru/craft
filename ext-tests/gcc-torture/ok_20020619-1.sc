// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020619-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the __SIZEOF_INT__ == 4 branch is kept (int32 = i32);
// c-note: ref is a SafeC keyword so ref becomes ref_val; the union is
// c-note: zero-initialised instead of __builtin_memset; union byte/word
// c-note: accesses are inside unsafe.
use libc = cinclude("stdlib.h");
struct U { c: [5]c_char, i: i32 }
fn ref_val() -> i32 {
    var u: U = U { c: [0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char] };
    unsafe {
        u.c[0] = 1 as c_char;
        u.c[1] = 2 as c_char;
        u.c[2] = 3 as c_char;
        u.c[3] = 4 as c_char;
        return u.i;
    }
}
fn main() -> i32 {
    var b: i32 = ref_val();
    if (b != 0x01020304 && b != 0x04030201) {
        libc.abort();
    }
    return 0;
}
