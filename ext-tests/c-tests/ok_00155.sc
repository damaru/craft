// source: refs/c-testsuite/tests/single-exec/00155.c
// tags: portable c89
// review: ok
// c-note: sizeof takes a type in SafeC, so sizeof((int) 1) is sizeof(i32);
// the value is discarded as a statement
fn main() -> i32 {
    sizeof(i32);
    return 0;
}