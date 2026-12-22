// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-cond-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noipa)) is dropped. The _Bool products (c * a) and
// c-note: (c & a) are sequenced with ifs on the bool values instead of
// c-note: converting bool to int. __builtin_nan becomes 0.0 / 0.0 as f32 and
// c-note: __builtin_abort becomes abort. The vector_size(4) types are
// c-note: one-element vectors here, so vf0 is concretized to the scalar f1
// c-note: with the same arguments, and its [0] reads become scalar results.
extern "C" {
    fn abort() -> void;
}
fn f(a: i32, b: i32, fa: f32, fb: f32) -> i32 {
    var c: bool = fa < fb;
    var c1: bool = fa >= fb;
    var r: i32 = 0;
    if (c) {
        r = r | a;
    }
    if (c1) {
        r = r | b;
    }
    return r;
}
fn f1(a: i32, b: i32, fa: f32, fb: f32) -> i32 {
    var c: bool = fa < fb;
    var c1: bool = fa >= fb;
    var r: i32 = 0;
    if (c) {
        r = r | (a & b);
    }
    if (c1) {
        r = r | (b & a);
    }
    return r;
}
fn main() -> i32 {
    var anan: f32 = (0.0 / 0.0) as f32;
    var zero: f32 = 0.0 as f32;
    if (f(-1, -1, anan, anan) != 0) {
        abort();
    }
    if (f(-1, -1, anan, zero) != 0) {
        abort();
    }
    if (f(-1, -1, zero, anan) != 0) {
        abort();
    }
    if (f(-1, -1, zero, zero) != -1) {
        abort();
    }
    if (f1(1, 1, anan, anan) != 0) {
        abort();
    }
    if (f1(1, 1, anan, zero) != 0) {
        abort();
    }
    if (f1(1, 1, zero, anan) != 0) {
        abort();
    }
    if (f1(1, 1, zero, zero) != 1) {
        abort();
    }
    if (f1(-1, -1, anan, anan) != 0) {
        abort();
    }
    if (f1(-1, -1, anan, zero) != 0) {
        abort();
    }
    if (f1(-1, -1, zero, anan) != 0) {
        abort();
    }
    if (f1(-1, -1, zero, zero) != -1) {
        abort();
    }
    return 0;
}
