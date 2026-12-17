// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35760.c
// tags: portable c89 gcc-ext
// c-note: __complex__ float is spelled as a (re, im) f32 pair, initialised
// c-note: to (0, 0) as in C.
struct cf_pair { re: f32, im: f32 }
fn foo() -> void {
    var iv: cf_pair = cf_pair { re: 0.0, im: 0.0 };
}
