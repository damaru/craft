// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/strcmp.c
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
fn strcmp(s1: ptr const c_char, s2: ptr const c_char) -> c_int {
    var p1: ptr const c_char = s1;
    var p2: ptr const c_char = s2;
    var a: c_char = 0;
    var b: c_char = 0;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        unsafe {
            a = *p1;
            b = *p2;
        }
        if (a == (0 as c_char) || a != b) {
            break;
        }
        unsafe {
            p1 = p1 + 1;
            p2 = p2 + 1;
        }
    }
    unsafe {
        a = *p1;
        b = *p2;
    }
    if (a == (0 as c_char) || b == (0 as c_char)) {
        return ((a as c_uchar) as c_int) - ((b as c_uchar) as c_int);
    }
    return (a as c_int) - (b as c_int);
}
