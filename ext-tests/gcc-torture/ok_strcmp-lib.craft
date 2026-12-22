// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcmp-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #include "lib/strcmp.c" is inlined by hand (builtins
// c-note: harness library file translated standalone, no main); the
// c-note: extern int inside_main becomes a zero-initialised var
// c-note: global read inside unsafe, the __OPTIMIZE__ guard is kept
// c-note: as that runtime check, and __noinline__ is dropped. Pointer
// c-note: parameters are copied to locals (E003); the C comma
// c-note: increments s1++, s2++ are sequenced in unsafe, as is the
// c-note: final byte subtraction via c_uchar casts.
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
