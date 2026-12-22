// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921203-2.c
// tags: portable c99 gcc-ext
// c-note: no va_arg ever reads the variadic arguments, so the
// c-note: variadic parameter and the va_start/va_end pair are
// c-note: dropped; the typedef becomes struct s_s and the
// c-note: uninitialized return value is zero-initialized.
struct s_s {
    x: c_char
}
fn f(arg0: i32) -> s_s {
    var back: s_s = s_s { x: 0 };
    return back;
}
