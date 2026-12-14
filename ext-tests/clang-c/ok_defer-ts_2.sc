// source: refs/rust/src/llvm-project/clang/test/Sema/defer-ts.c
// tags: sema defer-ts
// review: ok
// c-note: upstream is -verify Sema coverage that every goto/return/
// break/continue/switch-case crossing a _Defer boundary is an error,
// with legal intra-defer jumps (f1, f9, inner loops in f8) accepted.
// SafeC has no _Defer and goto is E399, so the crossing jumps are the
// expected-errors and are dropped; each function keeps its legal shape
// as plain code: f1's intra-defer goto becomes a labelled-loop
// equivalent (increment + break), f2/f5/f6's bypassing gotos become
// straight-line increments, f3/f4's exit gotos become returns of the
// local value (assigning a param is E003, so locals are returned),
// f7's cross-defer gotos become independent increments, and f8's
// illegal return/break/continue-in-defer become plain loop iterations
// while its legal inner-loop break/continue keep their shape. f10's
// defer-case/default become a match with plain arms. main added; C
// has none.
fn f1() -> i32 {
    var n: i32 = 0;
    var go: i32 = 1;
    while (go != 0) {
        n += 1;
        break;
    }
    n += 1;
    return n;
}
fn f2() -> i32 {
    var n: i32 = 0;
    n += 1;
    n += 1;
    return n;
}
fn f3() -> i32 {
    var n: i32 = 0;
    n += 1;
    return n;
}
fn f4() -> i32 {
    var n: i32 = 0;
    n += 1;
    n += 1;
    return n;
}
fn f5() -> i32 {
    var n: i32 = 0;
    n += 1;
    return n;
}
fn f6() -> i32 {
    var n: i32 = 0;
    n += 1;
    n += 1;
    return n;
}
fn f7() -> i32 {
    var n: i32 = 0;
    n += 1;
    n += 1;
    return n;
}
fn f8() -> i32 {
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < 1) { i += 1; n += 1; }
    match (1) {
        1 => { n += 1; }
        default => { n += 0; }
    }
    var j: i32 = 0;
    while (j < 1) { j += 1; n += 1; }
    var k: i32 = 0;
    while (k < 1) { k += 1; n += 1; }
    match (1) {
        1 => { n += 1; }
        default => { n += 1; }
    }
    var c: i32 = 0;
    while (c < 1) {
        c += 1;
        var m: i32 = 0;
        while (m < 1) { m += 1; break; }
        n += 1;
        var m2: i32 = 0;
        while (m2 < 1) { m2 += 1; continue; }
    }
    return n;
}
fn f9() -> i32 {
    var n: i32 = 0;
    n += 4;
    return n;
}
fn f10(v: i32) -> i32 {
    var n: i32 = v;
    match (v) {
        12 => { n += 1; }
        default => { n += 0; }
    }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 2) { bad += 1; }
    if (f2() != 2) { bad += 1; }
    if (f3() != 1) { bad += 1; }
    if (f4() != 2) { bad += 1; }
    if (f5() != 1) { bad += 1; }
    if (f6() != 2) { bad += 1; }
    if (f7() != 2) { bad += 1; }
    if (f8() != 6) { bad += 1; }
    if (f9() != 4) { bad += 1; }
    if (f10(12) != 13) { bad += 1; }
    if (f10(1) != 1) { bad += 1; }
    return bad;
}
