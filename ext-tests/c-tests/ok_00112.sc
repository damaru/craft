// source: refs/c-testsuite/tests/single-exec/00112.c
// tags: portable c89
// review: fixed the pointer was null, inverting the C result; a non-null pointer now mirrors "abc" != NULL
// c-note: "abc" == (void *)0 compares a string to null; SafeC str has no ==
// against null, so a non-null ptr void stands in for the string address
fn main() -> i32 {
    var x: i32 = 0;
    var p: ptr void = (&x) as ptr void;
    if (p == null) { return 1; }
    return 0;
}
