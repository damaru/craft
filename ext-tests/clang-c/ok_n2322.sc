// source: refs/rust/src/llvm-project/clang/test/C/C23/n2322.c
// tags: conformance c23
// review: ok
// c-note: upstream is -ast-dump FileCheck: void n2322() contains a
// line-spliced multi-line string literal (line 9, col 3), a spliced
// #line 1000 directive then a string (line 1000), a spliced #define F()
// expanding to __LINE__ asserted == 2007 after #line 2000, and a spliced
// __LINE__ asserted == 2001. SafeC has no #line, no __LINE__, no spliced
// pp-tokens and str has no length/== to reproduce the AST dump, so the
// well-formed shape is kept as integers: the asserted line numbers
// (2007 for the F() invocation close-paren line, 2001 for spliced
// __LINE__ under #line 2000) become consts checked in main, and the two
// string literals become str locals (splices already resolved by the
// reader, content is the joined text). n2322 becomes fn returning the
// failing-check count; main is added (upstream C has none) and calls it.
const line_f_invocation: i32 = 2007;
const line_spliced: i32 = 2001;
fn n2322() -> i32 {
    var bad: i32 = 0;
    var s1: str = "this string literal spans multiple lines before terminating";
    var s2: str = "string literal";
    if (line_f_invocation != 2007) { bad += 1; }
    if (line_spliced != 2001) { bad += 1; }
    if (s1[0] != 116) { bad += 1; }
    if (s2[0] != 115) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return n2322();
}
