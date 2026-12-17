// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strrchr-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/strrchr.c; that included
// c-note: content is inlined here by hand and translated
// c-note: standalone (no main invented), as in the lib file.
// c-note: the __vxworks-guarded extra includes are not taken.
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
// c-note: the do/while(i-- != 0) backward scan is sequenced with a local
// c-note: length counter and a backward-walking pointer.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char {
    var sp: ptr const c_char = s;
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
        if (ch == (0 as c_char)) {
            break;
        }
        i += 1;
        unsafe {
            sp = sp + 1;
        }
    }
    var curr: ptr const c_char = sp;
    while (true) {
        var ch2: c_char = 0;
        var eq: bool = false;
        var result: ptr c_char = null;
        unsafe {
            ch2 = *curr;
            eq = (ch2 as c_int) == c;
            result = curr as ptr c_char;
        }
        if (eq) {
            return result;
        }
        if (i == 0) {
            break;
        }
        i -= 1;
        unsafe {
            curr = curr - 1;
        }
    }
    return null;
}
fn rindex(s: ptr const c_char, c: c_int) -> ptr c_char {
    return strrchr(s, c);
}
