// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncpy-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/strncpy.c; that included
// c-note: content is inlined here by hand and translated
// c-note: standalone (no main invented), as in the lib file.
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
// c-note: __SIZE_TYPE__ size_t is usize; the while (n--) padding
// c-note: loop is sequenced as a test-then-decrement loop.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strncpy(s1: ptr c_char, s2: ptr const c_char, var n: usize) -> ptr c_char {
    var dest: ptr c_char = s1;
    var d1: ptr c_char = s1;
    var s2p: ptr const c_char = s2;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = *s2p;
        }
        if (ch == (0 as c_char) || n == 0) {
            break;
        }
        unsafe {
            *d1 = ch;
            d1 = d1 + 1;
            s2p = s2p + 1;
        }
        n -= 1;
    }
    while (n > 0) {
        unsafe {
            *d1 = 0 as c_char;
            d1 = d1 + 1;
        }
        n -= 1;
    }
    return dest;
}
