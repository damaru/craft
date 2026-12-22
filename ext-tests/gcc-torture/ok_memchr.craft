// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/memchr.c
// tags: portable c89 needs-libc gcc-ext
// c-note: harness test file translated standalone (no main invented;
// c-note: main_test is kept as a void fn); the string literal becomes
// c-note: a c_char array whose first element is taken as ptr const
// c-note: c_char; pointer offsets and casts to ptr const void are done by
// c-note: helpers whose arithmetic/casts are inside unsafe;
// c-note: __builtin_memchr becomes the extern memchr (the same call
// c-note: the rest of the file already makes).
extern "C" {
    fn abort() -> void;
    fn memchr(s: ptr const void, c: c_int, n: usize) -> ptr void;
}
const foo_arr: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
fn to_void(p: ptr const c_char) -> ptr const void {
    var r: ptr const void = null;
    unsafe {
        r = p as ptr const void;
    }
    return r;
}
fn add_void(p: ptr const c_char, off: i32) -> ptr void {
    var r: ptr void = null;
    unsafe {
        r = (p + (off as usize)) as ptr void;
    }
    return r;
}
fn main_test() -> void {
    var foo1: ptr const c_char = (&foo_arr[0]) as ptr const c_char;
    if (memchr(to_void(foo1), 'x' as c_int, 11) != null) {
        abort();
    }
    if (memchr(to_void(foo1), 'o' as c_int, 11) != add_void(foo1, 4)) {
        abort();
    }
    if (memchr(to_void(foo1), 'w' as c_int, 2) != null) {
        abort();
    }
    if (memchr(add_void(foo1, 5), 'o' as c_int, 6) != add_void(foo1, 7)) {
        abort();
    }
    if (memchr(to_void(foo1), 'd' as c_int, 11) != add_void(foo1, 10)) {
        abort();
    }
    if (memchr(to_void(foo1), 'd' as c_int, 10) != null) {
        abort();
    }
    if (memchr(to_void(foo1), 0 as c_int, 11) != null) {
        abort();
    }
    if (memchr(to_void(foo1), 0 as c_int, 12) != add_void(foo1, 11)) {
        abort();
    }
    if (memchr(to_void(foo1), 'r' as c_int, 11) != add_void(foo1, 8)) {
        abort();
    }
}
