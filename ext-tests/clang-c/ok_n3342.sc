// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3342.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -verify: typedef int f(void); then const f one,
// volatile f two, const volatile f three are warnings (qualifiers on
// function type have no effect; Clang strips them), and _Atomic f four
// is an expected error. SafeC has no qualifiers on function types and
// no _Atomic, so the typedef becomes a fn-pointer type alias
// `type f3342 = () -> i32;` (a fn type, not an object type, so no
// const/volatile/atomic object is built from it). The warning sites
// one/two/three become plain named fns with that return type
// returning distinct values (the qualifier-stripped declarations kept
// as callable shape); the _Atomic error site four is made well formed
// as the same plain fn returning 4, keeping its shape. main is added
// (C has none) and checks the four return values.
type f3342 = () -> i32;

fn one() -> i32 { return 1; }
fn two() -> i32 { return 2; }
fn three() -> i32 { return 3; }
fn four() -> i32 { return 4; }

fn main() -> i32 {
    var bad: i32 = 0;
    var p: f3342 = one;
    if (one() != 1) { bad += 1; }
    if (two() != 2) { bad += 1; }
    if (three() != 3) { bad += 1; }
    if (four() != 4) { bad += 1; }
    if (p() != 1) { bad += 1; }
    return bad;
}
