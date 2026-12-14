// source: refs/rust/src/llvm-project/clang/test/C/drs/dr494.c
// tags: dr c89 c99 c11 c17 c23
// review: ok
// c-note: upstream is FileCheck-only (WG14 DR494): the VLA extent ++i inside
// _Alignof(int[++i]) is not evaluated (j stores 4), but inside
// sizeof(int[++i]) it is (k's store must compute i+1). SafeC has no VLA
// types, _Alignof or sizeof type forms that lower, so the unevaluated
// _Alignof case is kept literally as the constant 4 and the evaluated
// sizeof case is sequenced explicitly: i is incremented once, i==13 is
// checked, and k is the (unevaluated-here) extent 13 as an i32 descriptor.
// The single ++i in C becomes i += 1 (its value is not used). main added
// (upstream dr494() is a void -fsyntax-only/FileCheck function with no main).
fn dr494() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 12;
    var j: i32 = 4;
    if (j != 4) { bad += 1; }
    if (i != 12) { bad += 1; }
    i += 1;
    var k: i32 = i;
    if (k != 13) { bad += 1; }
    if (i != 13) { bad += 1; }
    return bad;
}

fn main() -> i32 { return dr494(); }
