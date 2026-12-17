// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46360.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the gnu_inline wrapper is defined under its C name strncpy
// c-note: and calls a hand-declared __builtin_strncpy stand-in
// c-note: (incidental builtin). __SIZE_TYPE__ is usize. The empty
// c-note: string literal argument is passed from a local c_char
// c-note: array (a literal does not coerce to a SafeC fn pointer).
extern "C" {
    fn strncpy_builtin(dest: ptr c_char, src: ptr const c_char, len: usize) -> ptr c_char;
}
fn strncpy(dest: ptr c_char, src: ptr const c_char, len: usize) -> ptr c_char {
    return strncpy_builtin(dest, src, len);
}
fn foo(s: ptr c_char) -> void {
    var empty_buf: [1]c_char = [0];
    strncpy(s, (&empty_buf[0 as usize]) as ptr const c_char, 0);
}
