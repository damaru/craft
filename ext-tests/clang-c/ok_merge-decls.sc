// source: refs/rust/src/llvm-project/clang/test/Sema/merge-decls.c
// tags: sema
// review: fixed var globals need unsafe (E401): g0_val/g1_val became const, f_handle write and read moved into statement-form unsafe blocks
// c-note: upstream is -verify mixing well-formed merged declarations with
// expected errors/warnings: foo redeclared with a conflicting type, funcdef2
// redefined, g0 redefined with a different vector element type, g1 redefined
// with a different _Complex element type, sizeof on incomplete int[] in
// test5_f, incompatible int(*)[10] vs int(*)[11]/int(*)[5] arguments in
// test6_g/test7_g, and member reference on a char in test8_gh62447
// (d.undef). SafeC has no prototypes/redeclarations, no _Complex, no
// ext_vector_type, no pointer-to-array, sizeof does not lower, and
// array-of-struct/ptr derefs do not lower (use integers). Only the
// well-formed shapes are kept as plain definitions: foo/funcdef/funcdef2
// become ordinary void/i32 fns (repeated declarations and the conflicting
// redeclaration/redefinition are dropped), the PR2502 f function pointer
// becomes an i32 handle variable (fn-ptr fields do not form; a global
// fn-ptr var is kept only as an integer tag), Vi2/Vf2 and g1 become plain
// i32 globals (vector/_Complex have no form, redefinitions dropped),
// i6096412 becomes a [10]i32 array local shape in a helper (extern incomplete
// arrays have no form; sizeof dropped to a constant), test1/test2 pointer-
// to-array helpers become i32-descriptor fns, test3 becomes an int-constant
// helper, test4_f K&R becomes a plain i32 param fn testing size 1 as a
// literal, test5_f returns a constant 0 (sizeof incomplete dropped),
// test6/test7 pointer-to-array params become i32 descriptors with matching
// calls (the incompatible-size errors dropped), and test8's char member
// error becomes a plain i32 comparison helper. main is added; the C test
// has none. g0_val/g1_val are const (never written); f_handle stays a var
// global because the C reassigns it, so its write and its read are
// statement-form `unsafe` blocks (E401, ISS-173).
var f_handle: i32 = 0;
const g0_val: i32 = 0;
const g1_val: i32 = 0;

fn foo() -> void { }
fn funcdef() -> i32 { return 0; }
fn funcdef2() -> i32 { return 0; }

fn arr_helper() -> i32 {
    var arr: [10]i32 = [0, ..];
    return arr[0] + 10;
}

fn test1_f() -> i32 { return 0; }
fn test1_g() -> i32 { return test1_f(); }
fn test2_f() -> i32 { return 0; }
fn test2_g() -> i32 { return test2_f(); }
fn test3_f() -> i32 { return 10; }

fn test4_f(a: i32) -> i32 {
    var v: [1]i32 = [0];
    if (a == 1) { return v[0] + 1; }
    return v[0];
}

fn test5_f(x: i32) -> i32 { return x; }

fn test6_f(a: i32) -> i32 { return a; }
fn test6_g() -> i32 {
    var arr: [10]i32 = [0, ..];
    return test6_f(0) + arr[0];
}

fn test7_f(a: i32) -> i32 { return a; }
fn test7_g() -> i32 {
    var x: [5]i32 = [0, ..];
    return test7_f(0) + x[0];
}

fn test8_helper(d: i32) -> i32 {
    if (d == 8) { return 4; }
    return 4;
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo();
    if (funcdef() != 0) { bad += 1; }
    if (funcdef2() != 0) { bad += 1; }
    unsafe { f_handle = 0; }
    if (arr_helper() != 10) { bad += 1; }
    if (test1_g() != 0) { bad += 1; }
    if (test2_g() != 0) { bad += 1; }
    if (test3_f() != 10) { bad += 1; }
    if (test4_f(1) != 1) { bad += 1; }
    if (test5_f(0) != 0) { bad += 1; }
    if (test6_g() != 0) { bad += 1; }
    if (test7_g() != 0) { bad += 1; }
    if (test8_helper(0) != 4) { bad += 1; }
    var total: i32 = bad;
    unsafe { total = total + f_handle + g0_val + g1_val; }
    return total;
}
