// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20100609-1.c
// tags: portable c89 needs-libc
// c-note: strtoul is an extern "C" declaration (the C declaration
// c-note: from the source). The while assignment
// c-note: (c = *p++) is sequenced explicitly; p is a var parameter
// c-note: because the body steps it, and p - 1 is formed in unsafe.
extern "C" {
    fn strtoul(s: ptr const c_char, end: ptr ptr c_char, base: c_int) -> c_ulong;
}
fn find_reloads(i: i32, var p: ptr c_char) -> i32 {
    var c: i32 = 0;
    while (true) {
        unsafe {
            c = (*p) as i32;
            p = p + 1;
        }
        if (c == 0) {
            break;
        }
        var pp: ptr c_char = null;
        unsafe {
            pp = p - 1;
        }
        var r: c_ulong = strtoul(pp as ptr const c_char, (&p) as ptr ptr c_char, 10);
        return r as i32;
    }
    return 0;
}
