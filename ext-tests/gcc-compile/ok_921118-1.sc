// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921118-1.c
// tags: portable c89 gcc-ext
// c-note: the inline keyword is dropped (no SafeC equivalent);
// c-note: the unspecified/int parameters and implicit int returns
// c-note: are spelled out, with return 0 added on fall-off. h is
// c-note: given an extern C declaration.
extern "C" {
    fn h(v: c_longlong) -> i32;
}
fn f(i: i32) -> i32 {
    h((i as c_longlong) * 2);
    return 0;
}
fn g() -> i32 {
    f(9);
    return 0;
}
