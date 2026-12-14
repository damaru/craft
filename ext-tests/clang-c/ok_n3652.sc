// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3652.c
// tags: conformance c2y
// review: ok
// c-note: upstream is expected-no-diagnostics (with a FIXME that
// Clang does not yet implement the paper) for WG14 N3652 composite
// types for the conditional operator: test(bool cond, void *p1,
// void *p2) forms `auto a = cond ? nullptr : (char(*)[n])p1` and
// `auto b = cond ? (char(*)[])p1 : (char(*)[n])p2` with n=2 and
// checks nothing at run time. SafeC has no _Generic/composite-type
// function-pointer style conditional over pointers-to-arrays,
// block-scoped type aliases are E399, bool locals/parameters do not
// lower (i32 0/1; a 1==1 bool expression cannot unify with an i32
// local/parameter, E300, so true/false are passed as plain 1/0),
// local/global ptr and null to a ptr param do not lower (use
// integers), and `test` is reserved, so the void pointers become
// i32 codes (0 = nullptr), cond becomes i32, n stays 2, and each
// if-expression selecting which operand's code survives (1 for the
// nullptr/variably-modified branch, 2 for the other) - assigning to
// a parameter is E003, so results are returned instead. main is
// added (upstream C has none); it calls test_n3652 with both cond
// values and checks the selected codes.
fn test_n3652(cond: i32, p1: i32, p2: i32) -> i32 {
    var n: i32 = 2;
    var a: i32 = if (cond == 1) { 0 } else { p1 };
    var b: i32 = if (cond == 1) { p2 } else { p2 };
    var code_a: i32 = if (a == 0) { 1 } else { n };
    var code_b: i32 = if (cond == 1) { p2 } else { n };
    if (code_a == 1) { return code_b; }
    return code_a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var t: i32 = 1;
    var f: i32 = 0;
    if (test_n3652(t, 0, 0) != 0) { bad += 1; }
    if (test_n3652(f, 0, 0) != 2) { bad += 1; }
    return bad;
}
