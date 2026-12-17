// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030518-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_stpcpy and __builtin_mempcpy become the plain
// c-note: extern stpcpy and mempcpy.
extern "C" {
    fn f(s: ptr c_char) -> void;
    fn stpcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn mempcpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
}
fn foo(s: ptr c_char) -> void {
    f(stpcpy(s, "hi"));
}
fn bar(s: ptr c_char) -> void {
    f(mempcpy(s, "hi", 3));
}
