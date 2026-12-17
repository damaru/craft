// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcat-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #include "lib/strcat.c" is inlined by hand (builtins
// c-note: harness library file translated standalone, no main); the
// c-note: extern int inside_main becomes a zero-initialised var
// c-note: global read inside unsafe, the __OPTIMIZE__ guard is kept
// c-note: as that runtime check, and __noinline__ is dropped. Pointer
// c-note: parameters are copied to locals (E003); the C
// c-note: *p++ = *src++ copy loop is sequenced explicitly in unsafe.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strcat(dst: ptr c_char, src: ptr const c_char) -> ptr c_char {
    var p: ptr c_char = dst;
    var sp: ptr const c_char = src;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        var v: c_char = 0;
        unsafe {
            v = *p;
        }
        if (v == (0 as c_char)) {
            break;
        }
        unsafe {
            p = p + 1;
        }
    }
    while (true) {
        var v2: c_char = 0;
        unsafe {
            v2 = *sp;
            *p = v2;
            p = p + 1;
            sp = sp + 1;
        }
        if (v2 == (0 as c_char)) {
            break;
        }
    }
    return dst;
}
