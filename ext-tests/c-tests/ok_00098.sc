// source: refs/c-testsuite/tests/single-exec/00098.c
// tags: portable c89
// review: ok
// c-note: L'\0' is a wide null character; SafeC has no wide literals, so the
// value 0 is used
fn main() -> i32 {
    return 0;
}
