// source: refs/rust/src/llvm-project/clang/test/Sema/warn-mixed-decls.c
// tags: sema c89
// review: ok
// c-note: upstream is a -verify file run at -std=c89/c99/c11 with
// -Wdeclaration-after-statement (and pedantic c89): the single
// diagnostic is in foo(), where `i += 1; int f = i;` mixes a
// declaration after a statement (warning text differs by standard:
// "mixing declarations and code is a C99 extension" pre-C99, else
// "incompatible with standards before C99"); the verify=none runs
// expect no diagnostics when the warning is not enabled.
// SafeC statement-after-declaration order is free, params cannot be
// assigned (E003, so `i += 1` is done through a local copy and the
// result returned), and there are no warnings, so foo keeps its
// shape (local, increment, then declaration) and returns a pair
// packed as result*10 + warns(std, enabled, after_stmt): warns is 1
// iff enabled==1 and the decl follows a statement (all three named
// standards warn; disabled/pedantic-off/C++ runs are modelled as
// enabled==0 -> 0). foo(41) gives f=42 with warns(89,1,1)==1.
// main is added (upstream has none) and checks 42 and the counts
// for the enabled/disabled configurations.
fn warns(std: i32, enabled: i32, after_stmt: i32) -> i32 {
    if (enabled == 0) { return 0; }
    if (after_stmt == 0) { return 0; }
    if (std == 89 || std == 99 || std == 11) { return 1; }
    return 0;
}
fn foo(i_in: i32) -> i32 {
    var i: i32 = i_in;
    i += 1;
    var f: i32 = i;
    return f * 10 + warns(89, 1, 1);
}
fn main() -> i32 {
    var bad: i32 = 0;
    var v: i32 = foo(41);
    if (v / 10 != 42) { bad += 1; }
    if (v % 10 != 1) { bad += 1; }
    if (warns(99, 1, 1) != 1) { bad += 1; }
    if (warns(11, 1, 1) != 1) { bad += 1; }
    if (warns(89, 0, 1) != 0) { bad += 1; }
    if (warns(99, 0, 1) != 0) { bad += 1; }
    if (warns(89, 1, 0) != 0) { bad += 1; }
    return bad;
}
