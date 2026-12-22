// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcpy-2-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #include "lib/strcpy.c" is inlined by hand (builtins
// c-note: harness library file translated standalone, no main); the
// c-note: extern int inside_main becomes a zero-initialised var
// c-note: global read inside unsafe, the __OPTIMIZE__ &&
// c-note: !__OPTIMIZE_SIZE__ guard is kept as that runtime check,
// c-note: and __noinline__ is dropped. Pointer parameters are
// c-note: copied to locals (E003); the C *d++ = *s++ loop is
// c-note: sequenced as store then increment in unsafe.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char {
    var dst: ptr c_char = d;
    var src: ptr const c_char = s;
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
            ch = *src;
            *dst = ch;
            dst = dst + 1;
            src = src + 1;
        }
        if (ch == (0 as c_char)) {
            break;
        }
    }
    return d;
}
