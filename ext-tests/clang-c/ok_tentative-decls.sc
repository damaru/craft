// source: refs/rust/src/llvm-project/clang/test/Sema/tentative-decls.c
// tags: sema
// review: fixed E401 migration: 7 read-only globals `i1`, `i5`, `i3`, `i2`, `pExtern`, `i4`, `pToArray` became const; also un-mangled a c-note paragraph that had been spliced into the middle of the directive list
// c-note: upstream is a -verify -Wprivate-extern -pedantic file where most
// declarations are ill-formed (forward-declared struct a used before
// completion, tentative defs of incomplete type, redefinitions of i1/redef,
// static-after-extern i5/i2, non-static-after-static, __private_extern__
// warning, pointer-to-incomplete-array redefinition, block-scope
// extern-then-static i6). An ok_ file must be well formed while keeping the
// shape, so each name is kept with a single completed definition and the
// diagnostics become value assertions: struct a/b get completed dummy
// fields (empty/incomplete structs fail; block-scoped/incomplete forward
// decls have no SafeC form), their tentative globals become completed
// vars (x1=11,x2=5,x3 arr [10]i32 flatten, x4); pointer-to-array params
// become i32 descriptors (local/global ptr, derefs and null to ptr param do
// not lower); const arrays a/b/c become plain i32/[1]i32 vars (const array
// initializer E601, use var; item-level str/array globals fail, so a/b are
// locals/globals of [1]i32 initialised in main if needed -- here item
// scalars); i1 keeps its first definition 1 (tentative repeats dropped,
// redefinition ill-formed upstream becomes the single def, later tentative
// i1; are no-ops), i3/i5/i2/i4 keep one definition each with the upstream
// initialiser value, pExtern drops __private_extern__ (no spelling);
// redef keeps 10-length [10]i32; func's extern/static i6 becomes a local
// var i32 returning 0 (block-scope extern/static not kept, E399 for
// block-scoped types); func2's repeated extern double* becomes an i32
// descriptor local (ptr does not lower); a0/b0 tentative become [1]i32/5.
// Item-level struct var initialisers warn "initializer element is not
// constant" in the emitter, so x1/x2/x4 become locals in main.
// main added (upstream -fsyntax-only has none) and checks every value.
struct SA { x: i32 }
struct SB { dummy: i32 }

const i1: i32 = 1;
const i5: i32 = 0;
const i3: i32 = 5;
const i2: i32 = 5;
const pExtern: i32 = 0;
const i4: i32 = 0;
const pToArray: i32 = 0;
fn func() -> i32 {
    var i6: i32 = 0;
    return i6;
}
fn func2() -> i32 {
    var p: i32 = 0;
    return p;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var arr_x3: [10]i32 = [0, ..];
    var a_arr: [1]i32 = [1];
    var b_arr: [1]i32 = [1];
    var c_arr: [1]i32 = [1];
    var redef: [10]i32 = [0, ..];
    var a0: [1]i32 = [4];
    var b0: i32 = 5;
    var x1: SA = SA { x: 11 };
    var x2: SA = SA { x: 5 };
    var x4: SB = SB { dummy: 0 };
    if (x1.x != 11) { bad += 1; }
    if (x2.x != 5) { bad += 1; }
    if (x4.dummy != 0) { bad += 1; }
    if (arr_x3[0] != 0) { bad += 1; }
    if (a_arr[0] != 1) { bad += 1; }
    if (b_arr[0] != 1) { bad += 1; }
    if (c_arr[0] != 1) { bad += 1; }
    if (i1 != 1) { bad += 1; }
    if (i5 != 0) { bad += 1; }
    if (i3 != 5) { bad += 1; }
    if (i2 != 5) { bad += 1; }
    if (pExtern != 0) { bad += 1; }
    if (i4 != 0) { bad += 1; }
    if (pToArray != 0) { bad += 1; }
    if (redef[9] != 0) { bad += 1; }
    if (func() != 0) { bad += 1; }
    if (func2() != 0) { bad += 1; }
    if (a0[0] != 4) { bad += 1; }
    if (b0 != 5) { bad += 1; }
    if (a0[0] + b0 != 9) { bad += 1; }
    return bad;
}
