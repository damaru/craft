// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/assert1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks the #assert/#unassert preprocessor extension and #if #predicate syntax. SafeC has no preprocessor and no #assert, so the directives and the conditional 'int fail' declarations they guard are dropped by hand. The gobble declaration that survived every #if in the original is kept as a zero-initialised var.
var gobble: i32 = 0;
fn main() -> i32 {
    return 0;
}
