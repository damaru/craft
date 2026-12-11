// source: refs/c-testsuite/tests/single-exec/00088.c
// tags: portable c89
// review: ok
// c-note: the C function pointer int (*)() is the pointer-to-function type
// ptr (() -> i32), the spelling that accepts null; a bare function type
// () -> i32 cannot hold null (E311)
var fptr: ptr (() -> i32) = null;
fn foo() -> i32 { return 0; }
fn main() -> i32 {
    if (fptr == null) { return 0; }
    return 1;
}
