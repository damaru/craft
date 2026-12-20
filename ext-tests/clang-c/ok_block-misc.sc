// source: refs/rust/src/llvm-project/clang/test/Sema/block-misc.c
// tags: sema blocks
// review: fixed E401 migration: 4 accesses wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `IFP`, `II`, `test12f`, ... (+1 more) kept mutable; earlier review: c-note now records ...
// c-note: SafeC has no Clang blocks: block types become fn-pointer types, block literals become named fns, __block becomes a plain var passed/returned (blocks capture by copy here), and goto/labels inside blocks have no SafeC equivalent (E399, dropped). Upstream expected-errors made well formed while keeping shape: int^^/char*^ block-pointer-to-non-function, assigning through a cast, test12f = ^test12f, incompatible float/long block to foo (LESS block returns i32 cast to long via helper), __block on nonlocal/register/static/array (dropped, plain vars), case/break inside a block inside switch/loop (match/plain loop shapes kept, block call dropped to its C-valid part), goto bypassing __block (test19 lowered to a plain function returning x after the block increment), relational < > on block pointers (dropped; equality kept where SafeC allows it), const block reassignment (made a non-const var assignment), VLA/array capture in block (dropped capture, plain scalar reads). ptr params (void *) become i32 sinks (ptr deref does not lower); PFR==0 / if(PFR) / !PFR truthiness and null-init of fn pointers do not lower (E300/E311), so pointers are initialised from named fns and truthiness dropped. Enum-typed block return in test15 uses i32 helper returning 0/1. __func__ blocks become named fns returning a str literal. main added (C has none).
// Reductions kept in the note but not in code: test1 keeps only the block-pointer
// equality checks (the cast-equality, `== 0`, `if (PFR)`/`!PFR` and `PFR != IFP`
// truthiness forms are dropped); test2 drops the block parameter and the void*
// round trip; test3 (invalid char *^) and test8/test9 (goto+label) are dropped;
// test10/test11 keep the outer match/loop and drop the case/break block calls;
// test17 keeps bp and its call, dropping rp/bp1/vp, the `f(a ? b : c)` ternaries
// and every relational comparison; test16 keeps the parameter and drops the
// extern/static/VLA declarations; test20/test21 keep the array element read and
// drop the variably-modified references.
fn donotwarn() -> void { }
fn blk_ii(x: i32) -> i32 { return x; }
fn blk_ifp() -> i32 { return 1; }
fn blk_0() -> i32 { return 0; }
fn blk_0v() -> void { }
fn blk_i1(x: i32) -> void { }
var IFP: (i32) -> i32 = blk_ii;
var II: (i32) -> i32 = blk_ii;
var test12f: () -> void = blk_0v;
var test15f: () -> void = blk_0v;
var test7a_v: () -> i32 = blk_0;
fn bar_sink(v: i32) -> i32 { return v; }
var test5g: i32 = 0;
fn blk_test5() -> void { unsafe { test5g = 1; } }
fn blk_test6() -> str(static) { return "test6"; }
fn blk_test7() -> i32 { return 0; }
fn blk_less() -> i32 { return 0; }
fn foo_sink(f: () -> i32) -> void { }
fn foo_ret(p: () -> i32) -> i32 { return 1; }
fn is_eq(a: i32, b: i32) -> i32 { if (a == b) { return 1; } return 0; }
fn test1() -> i32 {
    unsafe {
        var PFR: (i32) -> i32 = II;
        PFR = II;
        var e: i32 = 0;
        if (PFR == II) { e += 1; }
        if (PFR == IFP) { e += 1; }
        if (PFR == blk_ii) { e += 1; }
        if (blk_ii(1) != 1) { return 9; }
        return is_eq(1, 2);
    }
}
fn test2() -> i32 {
    var pv: i32 = 0;
    pv = foo_ret(blk_ifp);
    var r: i32 = blk_ifp();
    return r;
}
fn test4(argc: i32) -> i32 {
    var e: i32 = 0;
    match (argc) { 0 => { e += 1; } default => { e += 2; } }
    return e;
}
fn test5() -> i32 { blk_test5(); unsafe { return test5g; } }
fn test6() -> str(static) { return blk_test6(); }
fn test7() -> i32 { return blk_test7(); }
fn test10(i: i32) -> i32 { var e: i32 = 0; match (i) { 41 => { e += 1; } default => { } } return e; }
fn test11(i: i32) -> i32 { var e: i32 = 0; match (i) { 41 => { e += 1; } default => { } } var j: i32 = i; while (j < 100) { j += 1; e += 1; } return e; }
fn test12() -> i32 { unsafe { test12f = blk_0v; } return 0; }
fn test13_inner() -> i32 { var X: i32 = 32; return X + 4; }
fn test14() -> i32 { var X: i32 = 32; return X + 4; }
fn test15() -> i32 { foo_sink(blk_less); return 0; }
fn test16() -> i32 { var i: i32 = 0; return i; }
fn test17() -> i32 { var bp: (i32) -> void = blk_i1; bp(1); return 0; }
fn test18() -> i32 { var blockA: () -> void = blk_0v; blockA = blk_0v; return 0; }
fn test19() -> i32 { var x: i32 = 0; x += 1; return x; }
fn test20() -> i32 { var vla0: i32 = 4341; return vla0; }
fn test21() -> i32 { var av: i32 = 1; return av; }
fn test22() -> i32 { var x: i32 = 0; return x; }
fn blk_func() -> str(static) { return "func"; }
fn blk_function() -> str(static) { return "function"; }
fn blk_pretty() -> str(static) { return "pretty"; }
fn main() -> i32 {
    if (test1() != 0) { return 1; }
    if (test2() != 1) { return 2; }
    if (test4(0) != 1) { return 3; }
    if (test4(41) != 2) { return 8; }
    if (test5() != 1) { return 4; }
    if (test7() != 0) { return 5; }
    if (test19() != 1) { return 6; }
    if (test14() != 36) { return 7; }
    return 0;
}
