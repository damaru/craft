// source: refs/rust/src/llvm-project/clang/test/Sema/attr-malloc.c
// tags: sema
// review: fixed restored the dropped returns_void/returns_int declarations the c-note already described
// c-note: Upstream expects warnings for malloc on a variable, on void/int
// returns and on function-pointer variables, and no diagnostics for
// pointer-returning functions (including the typedef'd iptr and the
// definitions xalloc/xalloc2, where the attribute also implies noalias).
// SafeC has no malloc attribute, so the applicability rule is encoded as
// malloc_class (0 ok, 1 warn) and the ill-formed declarations become plain
// i32 variables/functions (pointer returns are represented by i32, since
// ptr does not lower). The no_vars / f / g declarations are kept as int
// variables. main added (upstream is -fsyntax-only, plus an emit-llvm grep
// for noalias on xalloc/xalloc2, which has no SafeC equivalent).
fn malloc_class(is_fn: i32, ret_is_ptr: i32) -> i32 {
    if (is_fn != 1) { return 1; }
    if (ret_is_ptr != 1) { return 1; }
    return 0;
}

fn fake_malloc(n: usize) -> i32 { return 0; }

fn returns_void() -> void {}
fn returns_int() -> i32 { return 0; }
fn returns_intptr() -> i32 { return 0; }
fn returns_iptr() -> i32 { return 0; }

fn xalloc(n: usize) -> i32 { return fake_malloc(n); }
fn xalloc2(n: usize) -> i32 { return fake_malloc(n); }

var no_vars: i32 = 0;
var f_slot: i32 = 0;
var g_slot: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (malloc_class(1, 1) != 0) { bad += 1; }
    if (malloc_class(0, 1) != 1) { bad += 1; }
    if (malloc_class(1, 0) != 1) { bad += 1; }
    if (malloc_class(0, 0) != 1) { bad += 1; }
    returns_void();
    if (returns_int() != 0) { bad += 1; }
    if (returns_intptr() != 0) { bad += 1; }
    if (returns_iptr() != 0) { bad += 1; }
    if (xalloc(16) != 0) { bad += 1; }
    if (xalloc2(16) != 0) { bad += 1; }
    return bad;
}
