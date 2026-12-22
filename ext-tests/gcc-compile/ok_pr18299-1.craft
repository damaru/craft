// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr18299-1.c
// tags: portable c89
// c-note: The self-initializer const int __t = (__t) (indeterminate
// c-note: in C) becomes 0; f has no return in C, so return __t is
// c-note: added. static inline becomes a plain fn.
fn f(i: i32) -> i32 {
    const __t: i32 = 0;
    return __t;
}
fn g() -> i32 {
    return f(0);
}
