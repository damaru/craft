// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/memcmp.c
// tags: portable c89 needs-libc gcc-ext
// c-note: Library helper translated standalone (no main invented).
// c-note: The extern inside_main becomes an own var global initialised to 0;
// c-note: the optimizing-build abort check on it is kept. Pointer
// c-note: dereferences, increments and casts are inside unsafe; post-
// c-note: increments/decrements in loop headers are sequenced explicitly.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn memcmp(s1: ptr const void, s2: ptr const void, var len: usize) -> c_int {
    var sp1: ptr const c_uchar = null;
    var sp2: ptr const c_uchar = null;
    unsafe {
        sp1 = s1 as ptr const c_uchar;
        sp2 = s2 as ptr const c_uchar;
        if (inside_main != 0) {
            abort();
        }
    }
    while (true) {
        if (len == 0) {
            break;
        }
        var eq: bool = true;
        unsafe {
            if (*sp1 != *sp2) {
                eq = false;
            }
        }
        if (!eq) {
            break;
        }
        unsafe {
            sp1 = sp1 + 1;
            sp2 = sp2 + 1;
        }
        len -= 1;
    }
    if (len == 0) {
        return 0;
    }
    var d: c_int = 0;
    unsafe {
        d = ((*sp1) as c_int) - ((*sp2) as c_int);
    }
    return d;
}
