// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35431.c
// tags: portable c89 gcc-ext
// c-note: __complex__ int is spelled as a (re, im) i32 pair; the C truth
// c-note: test if (k) becomes either component nonzero.
struct ci_pair { re: i32, im: i32 }
extern "C" {
    fn bar() -> void;
}
fn foo(i: i32) -> void {
    var k: ci_pair = ci_pair { re: 0, im: 0 };
    if (i != 0) { k = ci_pair { re: 1, im: 0 }; }
    for (var j: i32 = 0; j < 1; j += 1) { }
    if ((k.re != 0) || (k.im != 0)) { bar(); }
}
