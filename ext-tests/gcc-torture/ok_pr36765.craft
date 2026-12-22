// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36765.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. __builtin_malloc
// c-note: becomes an extern "C" malloc of 16 bytes (4 * sizeof(int)
// c-note: with sizeof(i32) = 4), and the returned ptr void is cast
// c-note: to ptr i32 inside unsafe.
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
}
fn foo(i: i32) -> i32 {
    var mp: ptr void = malloc(16 as usize);
    var p: ptr i32 = null;
    var rv: i32 = 0;
    unsafe {
        p = mp as ptr i32;
        *p = 0;
        p[i as usize] = 1;
        rv = *p;
    }
    return rv;
}
fn main() -> i32 {
    if (foo(0) != 1) {
        abort();
    }
    return 0;
}
