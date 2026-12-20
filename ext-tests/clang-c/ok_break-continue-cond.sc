// source: refs/rust/src/llvm-project/clang/test/Sema/break-continue-cond.c
// flags: --lint unreachable_code=allow
// tags: sema c99
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `arr` kept mutable
// c-note: upstream is -verify over c90/c99/c2y/c++20: break/continue inside
// a GNU statement expression in a loop/switch controlling expression or a
// for-init/cond/incr is an error unless an outer loop/switch encloses it;
// well-formed configurations are inside in_outer_loop/in_outer_switch where
// the statement expressions use the outer loop/switch. SafeC has no GNU
// statement expressions and no break/continue in expressions, so each
// ({continue;1;})/({break;1;}) controlling expression becomes the literal
// 1, and the inner while/for/do/switch loops keep their shape in the two
// legal functions. The illegal configurations of err() are reduced to the
// legal loop forms (break/continue in a real loop body); an ok_ test must
// check clean. The C++ range-for configurations are dropped (SafeC is the
// C configuration). switch becomes match; true does not lower in while
// conditions, so constant conditions use 1==1. main added (C has none).
var arr: [5]i32 = [0, 0, 0, 0, 0];
fn err(q: i32) -> i32 {
    var n: i32 = q * 0;
    var go: i32 = 1;
    while (1 == 1) { n += 1; break; }
    while (go != 0) { n += 1; break; }
    var i: i32 = 0;
    while (i < 1) { i += 1; continue; }
    while (i < 1) { i += 1; break; }
    for (var k: i32 = 0; k < 1; k += 1) { n += 1; break; }
    for (var m: i32 = 0; m < 1; m += 1) { n += 1; continue; }
    match (q) {
        default => { n += 1; }
    }
    return n;
}
fn in_outer_loop(q: i32) -> i32 {
    var n: i32 = q * 0;
    var i: i32 = 0;
    for (var outer: i32 = 0; outer < 1; outer += 1) {
        while (1 == 1) { n += 1; break; }
        while (1 == 1) { n += 1; break; }
        i = 0;
        while (i < 1) { i += 1; continue; }
        i = 0;
        while (i < 1) { i += 1; break; }
        for (var k: i32 = 0; k < 1; k += 1) { n += 1; if (i == 0) { continue; } }
        match (q) {
            default => { n += 1; }
        }
        unsafe { n += arr[0]; }
    }
    return n;
}
fn in_outer_switch(y: i32) -> i32 {
    var n: i32 = y * 0;
    var i: i32 = 0;
    match (y) {
        default => {
            while (1 == 1) { n += 1; break; }
            i = 0;
            while (i < 1) { i += 1; break; }
            for (var k: i32 = 0; k < 1; k += 1) { n += 1; break; }
            match (y) {
                default => { n += 1; }
            }
        }
    }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (err(1) < 1) { bad += 1; }
    if (in_outer_loop(1) < 1) { bad += 1; }
    if (in_outer_switch(1) < 1) { bad += 1; }
    return bad;
}
