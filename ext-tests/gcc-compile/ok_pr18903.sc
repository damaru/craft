// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr18903.c
// tags: portable c89 gcc-ext
// c-note: The discarded &&ff label-value expression is dropped. The
// c-note: direct goto end is flattened: f = s after it is unreachable
// c-note: and dropped, as is the end: label at the function exit.
// c-note: Both parameters are var because the body assigns s.
fn g(var s: i32, var f: i32) -> void {
    s = f;
}
