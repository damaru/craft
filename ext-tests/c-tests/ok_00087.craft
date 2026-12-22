// source: refs/c-testsuite/tests/single-exec/00087.c
// tags: portable c89
// review: ok
struct S { fptr: () -> i32 }
fn foo() -> i32 {
    return 0;
}
fn main() -> i32 {
    var v: S = S { fptr: foo };
    v.fptr = foo;
    return v.fptr();
}
