// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941019-1.c
// tags: portable c89 gcc-ext
// c-note: __complex__ long double becomes a struct pair (re, im) of
// c-note: f64; there is no complex or long-double SafeC type.
struct complex_ld {
    re: f64,
    im: f64
}
fn sub(cld: complex_ld) -> complex_ld {
    return cld;
}
