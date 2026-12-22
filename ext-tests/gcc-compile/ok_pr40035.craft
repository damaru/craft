// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40035.c
// tags: portable c89 needs-libc
// c-note: __SIZE_TYPE__ size_t becomes usize. memmove/strlen come
// c-note: from cinclude string.h instead of the local declarations.
// c-note: val is a var parameter (val--). The param+strlen targets
// c-note: and negative indexes are computed inside unsafe; the
// c-note: memmove arguments are cast to ptr void / ptr const void.
use st = cinclude("string.h");
fn foo(param: ptr c_char, var val: ptr c_char) -> i32 {
    if (val != null) {
        var lp: usize = st.strlen(param);
        var t1: ptr c_char = null;
        var t2: ptr c_char = null;
        unsafe {
            t1 = param + lp + 1;
            t2 = param + lp + 2;
        }
        if (val == t1) {
            unsafe {
                val[((0 as usize) - 1)] = ('=' as c_char);
            }
        } else {
            if (val == t2) {
                unsafe {
                    val[((0 as usize) - 2)] = ('=' as c_char);
                }
                var lv: usize = st.strlen(val);
                var dst: ptr void = null;
                var src: ptr const void = null;
                unsafe {
                    dst = (val - 1) as ptr void;
                    src = val as ptr void as ptr const void;
                }
                st.memmove(dst, src, lv + 1);
                unsafe {
                    val = val - 1;
                }
            }
        }
    }
    return 0;
}
