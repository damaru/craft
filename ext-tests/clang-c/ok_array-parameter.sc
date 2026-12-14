// source: refs/rust/src/llvm-project/clang/test/Sema/array-parameter.c
// tags: sema
// review: fixed rewrote the garbled c-note sentence and listed the f9c twin
// c-note: upstream -Warray-parameter: redeclarations of array parameters with
// c-note: mismatched bounds (f1 int[]->int[2], f2 int[3]->int[2], f8 int[*]->int[n],
// c-note: f9 pointer/array mix) warn; const/static/restrict/volatile qualifiers and
// c-note: [*] vs [] are accepted silently. SafeC arrays as parameters decay
// c-note: differently and redeclaring a fn with a different signature is not
// c-note: expressible, so each fN is one definition whose parameter keeps the FIRST
// c-note: declared bound shape as a scalar descriptor (an element value, plus the
// c-note: bound as a second i32 for f8). The warning cases become distinct
// c-note: suffixed twins f1b/f2b/f8b/f9b (and f9c, because f9 has three
// c-note: declarations) carrying the second bound, so both shapes check clean.
// c-note: ok_ must check clean. main added; C test is -fsyntax-only.
fn f0(a: i32) -> i32 { return a; }
fn f1(a: i32) -> i32 { return a; }
fn f1b(a2: i32) -> i32 { return a2; }
fn f2(a3: i32) -> i32 { return a3; }
fn f2b(a2: i32) -> i32 { return a2; }
fn f3(a: i32) -> i32 { return a; }
fn f4(a: i32) -> i32 { return a; }
fn f5(a: i32) -> i32 { return a; }
fn f6(a: i32) -> i32 { return a; }
fn f7(a: i32) -> i32 { return a; }
fn f8(n: i32, a: i32) -> i32 { return n + a; }
fn f8b(n: i32, a: i32) -> i32 { return n + a; }
fn f9(a: i32) -> i32 { return a; }
fn f9b(a: i32) -> i32 { return a; }
fn f9c(a: i32) -> i32 { return a; }

fn main() -> i32 {
    var bad: i32 = 0;
    var arr: [3]i32 = [1, 2, 3];
    if (f0(arr[0]) != 1) { bad += 1; }
    if (f1(arr[0]) != 1) { bad += 1; }
    if (f1b(2) != 2) { bad += 1; }
    if (f2(3) != 3) { bad += 1; }
    if (f2b(2) != 2) { bad += 1; }
    if (f3(2) != 2) { bad += 1; }
    if (f4(2) != 2) { bad += 1; }
    if (f5(2) != 2) { bad += 1; }
    if (f6(2) != 2) { bad += 1; }
    if (f7(0) != 0) { bad += 1; }
    if (f8(3, arr[2]) != 6) { bad += 1; }
    if (f8b(2, arr[1]) != 4) { bad += 1; }
    if (f9(arr[0]) != 1) { bad += 1; }
    if (f9b(2) != 2) { bad += 1; }
    if (f9c(2) != 2) { bad += 1; }
    return bad;
}
