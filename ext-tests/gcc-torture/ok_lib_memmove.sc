// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/memmove.c
// tags: portable c89 needs-libc gcc-ext
// c-note: Library helper translated standalone (no main invented).
// c-note: The extern inside_main becomes an own var global initialised to 0;
// c-note: the optimizing-build abort check on it is kept. Pointer
// c-note: dereferences, increments and casts are inside unsafe; post-
// c-note: increments/decrements in loop headers are sequenced explicitly.
// c-note: The srcp < dstp pointer ordering compares both pointers cast to
// c-note: usize inside unsafe.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn memmove(dst: ptr void, src: ptr const void, var n: usize) -> ptr void {
    var srcp: ptr const c_char = null;
    var dstp: ptr c_char = null;
    unsafe {
        srcp = src as ptr const c_char;
        dstp = dst as ptr c_char;
        if (inside_main != 0) {
            abort();
        }
    }
    var rev: bool = false;
    unsafe {
        rev = (srcp as usize) < (dstp as usize);
    }
    if (rev) {
        while (true) {
            if (n == 0) {
                break;
            }
            n -= 1;
            unsafe {
                dstp[n] = srcp[n];
            }
        }
    } else {
        while (true) {
            if (n == 0) {
                break;
            }
            unsafe {
                *dstp = *srcp;
                dstp = dstp + 1;
                srcp = srcp + 1;
            }
            n -= 1;
        }
    }
    return dst;
}
fn bcopy(src: ptr const void, dst: ptr void, n: usize) -> void {
    var r: ptr void = memmove(dst, src, n);
}
