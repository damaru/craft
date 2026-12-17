// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/strcat.c
// tags: portable c89 needs-libc gcc-ext
// c-note: Library helper translated standalone (no main invented).
// c-note: The extern inside_main becomes an own var global initialised to 0;
// c-note: the optimizing-build abort check on it is kept. Pointer
// c-note: dereferences, increments and casts are inside unsafe; post-
// c-note: increments/decrements in loop headers are sequenced explicitly.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strcat(dst: ptr c_char, src: ptr const c_char) -> ptr c_char {
    var p: ptr c_char = dst;
    var sp: ptr const c_char = src;
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    while (true) {
        var v: c_char = 0;
        unsafe {
            v = *p;
        }
        if (v == 0) {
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
        if (v2 == 0) {
            break;
        }
    }
    return dst;
}
