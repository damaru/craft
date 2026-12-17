// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/strcpy.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ &&
// c-note: !__OPTIMIZE_SIZE__ guard is kept as a runtime inside_main check
// c-note: (SafeC has no __OPTIMIZE__); inside_main is a var global read
// c-note: inside unsafe; pointer parameters are copied to locals (ptr
// c-note: parameter bindings are immutable, E003); the C
// c-note: *d++ = *s++ is sequenced as store then increment in unsafe.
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
