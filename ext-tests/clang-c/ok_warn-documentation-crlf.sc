// source: refs/rust/src/llvm-project/clang/test/Sema/warn-documentation-crlf.c
// tags: sema
// review: ok
// c-note: upstream is a CRLF-line-endings crash regression test: a
// Doxygen block comment (@param abc) over a prototype made clang
// crash while printing a diagnostic; there are no -verify
// expectations (the RUN line deliberately omits -verify). SafeC has
// no documentation-comment diagnostics, so the shape is kept as the
// prototype made concrete: nocrash1(qwerty) as an identity function
// over i32 (its parameter name is kept), the @param comment dropped
// with the code. main is added (upstream has none) and calls it.
fn nocrash1(qwerty: i32) -> i32 {
    return qwerty;
}

fn main() -> i32 {
    if (nocrash1(42) != 42) { return 1; }
    if (nocrash1(0) != 0) { return 1; }
    return 0;
}
