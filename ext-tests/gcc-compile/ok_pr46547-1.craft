// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46547-1.c
// tags: portable c89 gcc-ext
// c-note: long double _Complex is represented as a struct pair
// c-note: (re, im) of f64 (no wider float or complex type); _Bool is
// c-note: bool. s is null-initialised (the C pointer is uninitialised).
// c-note: *s++ is sequenced: read the pointee, then step s, both in
// c-note: unsafe; the complex value is truthy if either part is.
struct ld_complex {
    re: f64,
    im: f64
}
fn foo() -> void {
    var d: bool = false;
    var s: ptr ld_complex = null;
    var val: ld_complex = ld_complex { };
    unsafe {
        val = *s;
        s = s + 1;
    }
    d = (val.re != 0.0) || (val.im != 0.0);
    if (d) {
    } else {
    }
}
