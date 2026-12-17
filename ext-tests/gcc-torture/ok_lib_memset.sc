// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/memset.c
// tags: portable c89 needs-libc gcc-ext
// c-note: Library helper translated standalone (no main invented).
// c-note: The extern inside_main becomes an own var global initialised to 0;
// c-note: the optimizing-build abort check on it is kept. Pointer
// c-note: dereferences, increments and casts are inside unsafe; post-
// c-note: increments/decrements in loop headers are sequenced explicitly.
// c-note: The n < 2 check after the loop runs with n already 0, as in C.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn memset(dst: ptr void, c: c_int, var n: usize) -> ptr void {
    var dstp: ptr c_char = null;
    unsafe {
        dstp = dst as ptr c_char;
        if (inside_main != 0) {
            abort();
        }
    }
    while (true) {
        if (n == 0) {
            break;
        }
        n -= 1;
        unsafe {
            dstp[n] = c as c_char;
        }
    }
    unsafe {
        if ((inside_main != 0) && (n < 2)) {
            abort();
        }
    }
    return dst;
}
