// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/memchr-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/memchr.c; that included
// c-note: content is inlined here by hand. It is a harness library
// c-note: file translated standalone (no main): the __noinline__
// c-note: attribute is dropped, the __OPTIMIZE__ guard is kept as a
// c-note: runtime inside_main check on a var global read inside
// c-note: unsafe, the void * parameter is cast to ptr const c_uchar
// c-note: inside unsafe, and the ++sp/--n loop step is sequenced.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn memchr(s: ptr const void, c: c_int, n: usize) -> ptr void {
    var uc: c_uchar = c as c_uchar;
    var sp: ptr const c_uchar = null;
    var nn: usize = n;
    var inside: i32 = 0;
    unsafe {
        sp = s as ptr const c_uchar;
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (nn != 0) {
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
        nn -= 1;
    }
    return null;
}
