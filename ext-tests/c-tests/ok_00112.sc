// source: refs/c-testsuite/tests/single-exec/00112.c
// tags: portable c89
// c-note: "abc" == (void *)0 compares a string to null; SafeC str has no ==
// against null, so the null pointer test is kept on a ptr void
fn main() -> i32 {
    var p: ptr void = null;
    if (p == null) { return 1; }
    return 0;
}
