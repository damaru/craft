// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strstr-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: harness library file translated standalone (no main invented):
// c-note: lib/strstr.c is inlined here; inside_main is a var global read
// c-note: inside unsafe; the __OPTIMIZE__ abort branch is kept
// c-note: unconditionally; pointer reads/writes/arithmetic are in unsafe
// c-note: and the immutable ptr params are copied to locals.
var inside_main: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn strstr(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char {
    var a: ptr const c_char = s1;
    var b: ptr const c_char = s2;
    var p: ptr const c_char = null;
    var q: ptr const c_char = null;
    unsafe {
        if (inside_main != 0) {
            abort();
        }
        while (*a != (0 as c_char)) {
            p = a;
            q = b;
            while (*q != (0 as c_char) && *p != (0 as c_char)) {
                if (*q != *p) {
                    break;
                }
                p = p + 1;
                q = q + 1;
            }
            if (*q == (0 as c_char)) {
                return a as ptr c_char;
            }
            a = a + 1;
        }
    }
    return null;
}
