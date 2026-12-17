// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr19357.c
// tags: portable c89
// c-note: long double is spelled f64 (there is no wider float type).
struct f {
    f: [8]f32
}
fn ftest(arg1: f, arg2: f64) -> f64 {
    return arg2;
}
