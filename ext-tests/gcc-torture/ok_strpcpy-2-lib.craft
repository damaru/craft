// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strpcpy-2-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/stpcpy.c; that included
// c-note: content is inlined here by hand. Harness library file
// c-note: translated standalone (no main): the __noinline__
// c-note: attribute is dropped and the __OPTIMIZE__ guard is kept
// c-note: as a runtime inside_main check on a var global read
// c-note: inside unsafe. Pointer parameters are copied to locals
// c-note: (ptr parameter bindings are immutable, E003);
// c-note: *dst++ = *src++ is sequenced as store then increments in
// c-note: unsafe, with the terminating NUL stored at the end.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn stpcpy(dst: ptr c_char, src: ptr const c_char) -> ptr c_char {
    var d1: ptr c_char = dst;
    var s1: ptr const c_char = src;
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
            ch = *s1;
        }
        if (ch == (0 as c_char)) {
            break;
        }
        unsafe {
            *d1 = ch;
            d1 = d1 + 1;
            s1 = s1 + 1;
        }
    }
    unsafe {
        *d1 = 0 as c_char;
    }
    return d1;
}
