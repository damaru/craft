// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/p18298.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: <stdbool.h>/<stdlib.h> are dropped (bool is a SafeC
// c-note: primitive; abort is extern). The gnu89 inline foo is a
// c-note: plain fn taking str; s becomes the var global array
// c-note: s_arr, accessed in unsafe, with "a" spelled as 97.
var s_arr: [2048]c_char = [97, ..];
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn str_ptr(s: str) -> ptr const c_char {
    var p: ptr const c_char = null;
    unsafe {
        p = raw_ptr(s) as ptr const c_char;
    }
    return p;
}
fn foo_fn(s_in: str) -> bool {
    var sp: ptr const c_char = null;
    unsafe {
        sp = (&s_arr[0]) as ptr const c_char;
    }
    return strcmp(sp, str_ptr(s_in)) == 0;
}
fn main() -> i32 {
    var i: i32 = 0;
    while (!foo_fn("")) {
        i += 1;
        unsafe {
            s_arr[0] = 0 as c_char;
        }
        if (i > 2) {
            abort();
        }
    }
    return 0;
}
