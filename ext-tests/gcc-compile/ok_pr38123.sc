// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38123.c
// tags: portable c89
// c-note: SafeC has no va_list/va_arg, so va_arg(ap, struct S) is
// c-note: concretised to dereferencing a ptr S (its sole use).
// c-note: test is a reserved name, hence test_fn.
struct S {
    i: i32,
    d: f64,
}
fn test_fn(x: ptr c_char, ap: ptr S) -> S {
    unsafe { return *ap; }
}
