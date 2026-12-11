// source: refs/c-testsuite/tests/single-exec/00121.c
// tags: portable c89
// review: ok
// c-note: the C prototypes for f and g become plain definitions ahead of
// main (the SafeC order); the unused global a is kept as a zeroed var;
// the parameter a shadows it as in C
var a: i32 = 0;
fn f(a: i32) -> i32 {
    return a;
}
fn g(a: i32) -> i32 {
    return a;
}
fn main() -> i32 {
    return f(1) - g(1);
}