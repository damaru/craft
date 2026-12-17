// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020409-1.c
// tags: portable c89 needs-cpp
// c-note: limits.h is resolved by hand: INT_MAX folds to 2147483647 (the
// c-note: cinclude limits.h module does not provide an INT_MAX item).
fn f(i: i32) -> i32 {
    var m: i32 = 2147483647 + 1;
    var v: i32 = i - (2 * m);
    return v;
}
