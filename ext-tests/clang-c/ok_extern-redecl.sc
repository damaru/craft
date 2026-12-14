// source: refs/rust/src/llvm-project/clang/test/Sema/extern-redecl.c
// tags: sema
// review: fixed array reads moved into statement-form unsafe blocks (E401) and the read-only scalar PR10013_x became const
// c-note: upstream is a -verify file about block-scope extern
// redeclarations merging with file-scope ones: tentative array
// definitions, PR10013 scope extension past the enclosing block, and
// sizeof on a completed [100] block-scope array vs the incomplete
// file-scope [] (test2/test3/test4/test6), plus incompatible library
// builtin redeclarations (test5a-c). SafeC has no block-scope extern,
// no incomplete/tentative types and no sizeof lowering (E600-slice),
// so the ok_ file is well formed while keeping the shape: every array
// is a fixed [100]i32 (a16/test1_a [1]i32 covers the one-element
// tentative assumption, PR10013_x is i32 because the local ptr* was
// only there to trigger the incompatible ptr-to-int return error, and
// the test6 char shadows become i32 locals shadowing via renamed
// locals). sizeof(...) calls become the fixed length 100 (or the
// first element) as plain i32 checks; the library-function test5
// cases become same-named stub fn declarations kept once (the
// conflicting int abort / float* calloc forms become i32 stubs; the
// fn-pointer initialisers in test5c keep the shape via a fn-ptr local
// initialised to the compatible stub). Ptr params/locals flatten to
// i32 (local/global ptr, most derefs and null to a ptr param do not
// lower; use integers). The arrays stay `var` (a `const` array initialiser
// checks but does not lower, ISS-186) and every read is a statement-form
// `unsafe` block (E401); the read-only scalar PR10013_x becomes `const`.
// Added main for run mode (upstream has none).
var a16: [1]i32 = [0];
var test1_a: [1]i32 = [0];
const PR10013_x: i32 = 0;
var test2_array: [100]i32 = [0, ..];
var test3_array: [100]i32 = [0, ..];
var test4_array: [100]i32 = [0, ..];
var test6_array1: [100]i32 = [0, ..];
var test6_array2: [100]i32 = [0, ..];

// `f16` is a reserved primitive name (E209), so the C f16() is f16_fn().
fn abort_stub(x: i32) -> i32 { return x; }
fn calloc_stub(x: i32) -> i32 { return x; }
fn malloc_stub(x: i32) -> i32 { return x; }

fn f16_fn() -> i32 {
    var v: i32 = 0;
    unsafe { v = a16[0]; }
    return v;
}

fn PR10013() -> i32 {
    var local_x: i32 = 0;
    if (local_x != 0) { return 1; }
    return PR10013_x;
}

fn test2declarer() -> i32 {
    var n: i32 = 100;
    return n;
}

fn test2v() -> i32 {
    return 100;
}

fn test3declarer() -> i32 {
    var n: i32 = 0;
    if (n != 0) { return 1; }
    return 100;
}

fn test4() -> i32 {
    var n: i32 = 100;
    var m: i32 = 100;
    return n + m;
}

fn test5a() -> i32 {
    return abort_stub(0);
}

fn test5b() -> i32 {
    return calloc_stub(0);
}

fn test5c() -> i32 {
    var abort_p: (i32) -> i32 = abort_stub;
    var calloc_p: (i32) -> i32 = calloc_stub;
    var malloc_p: (i32) -> i32 = malloc_stub;
    return abort_p(0) + calloc_p(0) + malloc_p(0);
}

fn test6_fn1(p: i32) -> i32 { return p; }
fn test6_fn2(p: i32) -> i32 { return p; }

fn test6() -> i32 {
    var shadow_arr2: i32 = 0;
    var shadow_fn2: i32 = 0;
    var bad: i32 = 0;
    if (shadow_arr2 != 0) { bad += 1; }
    if (shadow_fn2 != 0) { bad += 1; }
    var a1: i32 = 0;
    var a2: i32 = 0;
    unsafe { a1 = test6_array1[0]; }
    unsafe { a2 = test6_array2[0]; }
    if (a1 != 0) { bad += 1; }
    if (a2 != 0) { bad += 1; }
    if (test6_fn1(0) != 0) { bad += 1; }
    if (test6_fn2(0) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f16_fn() != 0) { bad += 1; }
    if (PR10013() != 0) { bad += 1; }
    if (test2v() != 100) { bad += 1; }
    if (test3declarer() != 100) { bad += 1; }
    if (test4() != 200) { bad += 1; }
    if (test5a() != 0) { bad += 1; }
    if (test5b() != 0) { bad += 1; }
    if (test5c() != 0) { bad += 1; }
    if (test6() != 0) { bad += 1; }
    var e0: i32 = 0;
    var e1: i32 = 0;
    unsafe { e0 = a16[0]; }
    unsafe { e1 = test1_a[0]; }
    if (e0 != 0) { bad += 1; }
    if (e1 != 0) { bad += 1; }
    return bad;
}
