// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strchr-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #include "lib/strchr.c" is inlined by hand (builtins
// c-note: harness library file translated standalone, no main); the
// c-note: extern int inside_main becomes a zero-initialised var
// c-note: global read inside unsafe, the __OPTIMIZE__ guard is kept
// c-note: as that runtime check, and __noinline__ is dropped. Pointer
// c-note: parameters are copied to locals (E003); dereferences and
// c-note: pointer arithmetic are in unsafe.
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
