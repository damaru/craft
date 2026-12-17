// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040216-1.c
// tags: portable c89
// c-note: chained & parenthesized pairwise (same operator).
fn foo(a: i32, b: i32, c: i32, d: i32) -> i32 {
    return ((~a) & (~b)) & ((~c) & (~d));
}
