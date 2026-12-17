// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/strchr.c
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
fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char {
    var sp: ptr const c_char = s;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        var eq: bool = false;
        var iszero: bool = false;
        var result: ptr c_char = null;
        unsafe {
            eq = (*sp as c_int) == c;
            iszero = *sp == (0 as c_char);
            result = sp as ptr c_char;
        }
        if (eq) {
            return result;
        }
        if (iszero) {
            return null;
        }
        unsafe {
            sp = sp + 1;
        }
    }
}
fn index(s: ptr const c_char, c: c_int) -> ptr c_char {
    return strchr(s, c);
}
