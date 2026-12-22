// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040610-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_inff() rewritten as an overflowing f32 product
// c-note: (1.0e38 * 1.0e38), whose value is +inf.
fn foo(x: f32) -> i32 {
    var inf: f32 = 1.0e38 * 1.0e38;
    if (x != inf) {
        return 1;
    }
    return 0;
}
