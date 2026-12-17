// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/strstr.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strstr(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char {
    var p1: ptr const c_char = s1;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        var c1: c_char = 0;
        unsafe {
            c1 = *p1;
        }
        if (c1 == (0 as c_char)) {
            break;
        }
        var p: ptr const c_char = p1;
        var q: ptr const c_char = s2;
        while (true) {
            var cp: c_char = 0;
            var cq: c_char = 0;
            unsafe {
                cp = *p;
                cq = *q;
            }
            if (cq == (0 as c_char) || cp == (0 as c_char)) {
                break;
            }
            if (cq != cp) {
                break;
            }
            unsafe {
                p = p + 1;
                q = q + 1;
            }
        }
        var cq2: c_char = 0;
        unsafe {
            cq2 = *q;
        }
        if (cq2 == (0 as c_char)) {
            var result: ptr c_char = null;
            unsafe {
                result = p1 as ptr c_char;
            }
            return result;
        }
        unsafe {
            p1 = p1 + 1;
        }
    }
    return null;
}
