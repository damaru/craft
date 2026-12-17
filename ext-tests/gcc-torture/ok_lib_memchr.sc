// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/memchr.c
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
fn memchr(s: ptr const void, c: c_int, var n: usize) -> ptr void {
    var uc: c_uchar = c as c_uchar;
    var sp: ptr const c_uchar = null;
    unsafe {
        sp = s as ptr const c_uchar;
        if (inside_main != 0) {
            abort();
        }
    }
    while (true) {
        if (n == 0) {
            break;
        }
        var found: bool = false;
        unsafe {
            if (*sp == uc) {
                found = true;
            }
        }
        if (found) {
            var r: ptr void = null;
            unsafe {
                r = sp as ptr void;
            }
            return r;
        }
        unsafe {
            sp = sp + 1;
        }
        n -= 1;
    }
    return null;
}
