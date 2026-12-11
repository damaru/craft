// source: refs/c-testsuite/tests/single-exec/00116.c
// tags: portable c89
// review: ok
// c-note: the parameter f shadows the fn name f in C; renamed here
fn f(p: i32) -> i32 {
    return p;
}
fn main() -> i32 {
    return f(0);
}
