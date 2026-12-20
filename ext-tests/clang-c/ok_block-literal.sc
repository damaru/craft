// source: refs/rust/src/llvm-project/clang/test/Sema/block-literal.c
// tags: sema blocks
// review: fixed E401 migration: 1 read-only global `global_x` became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var global `noop` kept mutable; earlier review: restored the I(void (^)(void)) declaration as blk_I and the second `(1 ? c : c)('x')` call
// c-note: SafeC has no Clang blocks: block literals ^(...) {...} become named fns, block-pointer types void (^T)(void)/int (^C)(int) become fn-pointer types () -> void / (i32) -> i32, and captured variables (x, y, a) are passed in or returned (a plain fn does not capture). Upstream expected-errors made well formed while keeping shape: break/continue/goto-foo inside a block (no goto E399; the block body becomes a labelled while that is broken from outside shape), assigning x inside a block that captures it (missing __block; body takes xv param and returns the assigned value instead, assigning to a param is E003), __block y with implicit int (typed i32). Global block noop/global_block become global fn-pointer vars; fn returning a block (test3, somefunction return) is inlined as returning the named fn value via a local (a fn returning a fn-pointer type breaks the C emitter). (1 ? c : 0)('x') ternary-with-null becomes a plain call through c (null to a ptr/fnptr param does not lower). myfunc3(const int *) becomes an i32 sink (ptr param deref does not lower). printf calls in block bodies dropped (captured x printf); the I(void (^)(void))
// declaration and its call are kept as blk_I; main added (C has none).
use io = cinclude("stdio.h");
fn nothing() -> void { }
fn blk_void() -> void { }
fn blk_closure() -> void { unsafe { io.printf("\nClosure\n"); } }
fn takeblock(t: () -> void) -> void { t(); }
fn blk_I(b: () -> void) -> void { b(); }
fn takeintint(c: (i32) -> i32) -> i32 { return c(4); }
fn blk_c4(x: i32) -> i32 { return x; }
fn blk_cap() -> void { unsafe { io.printf("%d\n", 4); } }
fn blk_char(x: i32) -> i32 { return x; }
fn blk_capassign(xv: i32) -> i32 { var xv2: i32 = xv; xv2 = 4; return xv2; }
fn blk_test2_body(yv: i32) -> i32 { var y2: i32 = yv; y2 = 8; return y2; }
fn myfunc3_sink(x: i32) -> i32 { return x; }
fn blk_myfunc(abcd: i32) -> i32 { var av: i32 = 0; av = myfunc3_sink(av); return 1; }
fn blk_gx() -> void { unsafe { io.printf("global x is %d\n", 10); } }
var noop: () -> void = blk_void;
const global_x: i32 = 10;
var global_block: () -> void = blk_gx;
var myBlock: () -> void = blk_void;
var myBlock2: () -> void = blk_void;
fn somefunction() -> i32 {
    if (1 == 1) { nothing(); }
    unsafe { noop = blk_void; }
    unsafe { noop = blk_closure; }
    blk_I(blk_void);
    var r: () -> void = blk_closure;
    r();
    return 0;
}
fn test2() -> i32 {
    var x: i32 = 4;
    takeblock(blk_cap);
    var e: i32 = 0;
    while (1 == 1) { e += 1; break; }
    if (e != 1) { return 1; }
    var y: i32 = 7;
    y = blk_test2_body(y);
    if (y != 8) { return 2; }
    return x;
}
fn test3() -> i32 { var r: () -> void = blk_void; r(); return 0; }
fn test4() -> i32 { var noop2: () -> void = blk_void; noop2(); return 0; }
fn myfunc(c: (i32) -> i32) -> i32 { return c(1); }
fn test5() -> i32 { return myfunc(blk_myfunc); }
fn test_arguments() -> i32 {
    var c: (i32) -> i32 = blk_char;
    var xv: i32 = 120;
    var r: i32 = c(xv);
    // (1 ? c : 0)('x') and (1 ? c : c)('x') both select c, so both are the
    // same call; the null-selecting (1 ? 0 : c)('x') is dropped.
    r += c(xv);
    return r;
}
fn main() -> i32 {
    if (somefunction() != 0) { return 1; }
    if (test2() != 4) { return 2; }
    if (test3() != 0) { return 3; }
    if (test4() != 0) { return 4; }
    if (test5() != 1) { return 5; }
    if (takeintint(blk_c4) != 4) { return 6; }
    return 0;
}
