// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/builtin_constant_p.c
// tags: portable c89 gcc-ext
// c-note: __builtin_constant_p(argc) is 0 for a runtime parameter, so
// c-note: the static array initializer folds to 0. The static local
// c-note: becomes a plain local array.
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var a: [1]i32 = [0, ..];
    return a[0];
}
