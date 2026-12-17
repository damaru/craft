// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncmp-2-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/strncmp.c; that included
// c-note: content is inlined here by hand and translated
// c-note: standalone (no main invented), as in the lib file.
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
// c-note: __SIZE_TYPE__ size_t is usize; c1/c2 are zero-initialised here
// c-note: (the C code returns c1 - c2 with c1/c2 unset when n is 0).
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strncmp(s1: ptr const c_char, s2: ptr const c_char, var n: usize) -> c_int {
    var u1: ptr const c_uchar = null;
    var u2: ptr const c_uchar = null;
    var c1: c_uchar = 0 as c_uchar;
    var c2: c_uchar = 0 as c_uchar;
    var inside: i32 = 0;
    unsafe {
        u1 = s1 as ptr const c_uchar;
        u2 = s2 as ptr const c_uchar;
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (n > 0) {
        unsafe {
            c1 = *u1;
            u1 = u1 + 1;
            c2 = *u2;
            u2 = u2 + 1;
        }
        if (c1 == (0 as c_uchar) || c1 != c2) {
            return (c1 as c_int) - (c2 as c_int);
        }
        n -= 1;
    }
    return (c1 as c_int) - (c2 as c_int);
}
