// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30564-2.c
// tags: portable c89 gcc-ext needs-libc
// c-note: static inline is dropped. __builtin_strcmp becomes
// c-note: string.h strcmp via cinclude; the discarded ternary
// c-note: result is sequenced as an if with the call as its
// c-note: body. RawOrEnc is a var global read and written inside
// c-note: unsafe. f falls off the end in C; return 0 added.
use st = cinclude("string.h");
var RawOrEnc: i32 = 0;
fn addpair(fp: i32, un: i32) -> void {
    unsafe {
        if ((RawOrEnc == 0) && (fp != un)) {
            RawOrEnc = 1;
        }
    }
}
fn f(un0: i32, a: ptr c_char, __s2_len: c_uint) -> i32 {
    addpair(un0, un0);
    if (__s2_len < (4 as c_uint)) {
        st.strcmp(a, "-");
    }
    return 0;
}
