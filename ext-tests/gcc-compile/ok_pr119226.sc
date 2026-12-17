// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr119226.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcspn is rewritten as an extern "C" strcspn
// c-note: (string.h); the x ? "" : "ab" reject string is selected through
// c-note: local c_char arrays (a string literal does not coerce to a
// c-note: ptr const c_char variable). Pointer arithmetic is in unsafe.
var a: [64]c_char = [0, ..];
extern "C" {
    fn bar() -> void;
    fn strcspn(s: ptr const c_char, reject: ptr const c_char) -> usize;
}
fn foo(x: i32) -> void {
    var empty_arr: [1]c_char = [0];
    var ab_arr: [3]c_char = ['a' as c_char, 'b' as c_char, 0];
    var rej: ptr const c_char = null;
    if (x != 0) {
        rej = (&empty_arr[0]) as ptr const c_char;
    } else {
        rej = (&ab_arr[0]) as ptr const c_char;
    }
    var b: ptr c_char = null;
    var n: usize = 0;
    unsafe {
        n = strcspn((&a[0]) as ptr const c_char, rej);
        b = (&a[0]) as ptr c_char;
        b = b + n;
    }
    var first: c_char = 0;
    unsafe {
        first = b[0];
    }
    if (first != (0 as c_char)) {
        bar();
    }
}
