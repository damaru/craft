// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/stpcpy.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins/lib helper translated standalone (no main); the
// c-note: extern int inside_main becomes a zero-initialised var
// c-note: global (SafeC has no extern globals), read inside unsafe.
// c-note: #ifdef __OPTIMIZE__ kept unconditionally; the noinline
// c-note: attribute is dropped. Pointer parameters are copied to
// c-note: locals (E003); dereferences and increments are in unsafe.
// c-note: The C *dst++ = *src++ loop is sequenced explicitly and
// c-note: returns the end pointer, as in C.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn stpcpy(dst: ptr c_char, src: ptr const c_char) -> ptr c_char {
    var dp: ptr c_char = dst;
    var sp: ptr const c_char = src;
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
            ch = *sp;
            if (ch == (0 as c_char)) {
                break;
            }
            *dp = ch;
            dp = dp + 1;
            sp = sp + 1;
        }
    }
    unsafe {
        *dp = 0;
    }
    return dp;
}
