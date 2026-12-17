// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strnlen-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/strnlen.c; that included
// c-note: content is inlined here by hand and translated
// c-note: standalone (no main invented), as in the lib file.
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
// c-note: __SIZE_TYPE__ size_t is usize; s[i] is walked with a local
// c-note: pointer, and n-- is sequenced after the nul test.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strnlen(s: ptr const c_char, n: usize) -> usize {
    var sp: ptr const c_char = s;
    var nn: usize = n;
    var i: usize = 0 as usize;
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
            ch = *sp;
        }
        if (ch == (0 as c_char) || nn == 0) {
            break;
        }
        i += 1;
        nn -= 1;
        unsafe {
            sp = sp + 1;
        }
    }
    return i;
}
