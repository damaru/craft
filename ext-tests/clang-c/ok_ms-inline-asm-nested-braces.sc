// source: refs/rust/src/llvm-project/clang/test/Parser/ms-inline-asm-nested-braces.c
// tags: parser ms-inline-asm
// review: ok
// c-note: upstream is a truncated -verify test: t_fail opens an MS
// __asm block with nested {{{ and never closes it, expecting notes for
// each unmatched brace and three expected-errors. SafeC has no inline
// assembly, so the truncated asm is dropped entirely and t_fail keeps
// its signature as a well-formed empty function returning 0 (the
// unterminated-block errors disappear with the asm -- ok_ must check
// clean). main is added for run mode (the C test has none) and calls
// t_fail, asserting 0.
fn t_fail() -> i32 {
    return 0;
}

fn main() -> i32 {
    return t_fail();
}
