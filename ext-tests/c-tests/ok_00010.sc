// source: refs/c-testsuite/tests/single-exec/00010.c
// tags: portable c89
// review: ok
// c-note: the C label "start" is a SafeC reserved word, renamed to "begin"
fn main() -> i32 { unsafe {
begin:
    goto next;
    return 1;
success:
    return 0;
next:
foo:
    goto success;
    return 1;
} }
