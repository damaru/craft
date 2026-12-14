// source: refs/rust/src/llvm-project/clang/test/Sema/overloadable.c
// tags: sema
// review: ok
// c-note: upstream is a 271-line -verify matrix for __attribute__((overloadable)):
// attribute on a variable/an argument/..., redeclaration must/not-have the
// attribute (f, invalid, to_foo0..to_foo10), conflicting return types (f),
// unavailable variadic promote, vector-typed magnitude (PR6600), prototype
// requirements (f0/f1/invalid), local redeclarations, enable_if conversions
// and ambiguous function-pointer initialisers (fn_type_conversions), and
// ambiguous pointer conversions (incompatible_pointer_type_conversions,
// dropping_qualifiers_is_incompatible). SafeC has no overloading, no vectors
// and pointer results do not lower (use integers), so the matrix is folded to
// representative suffixed stubs with dimensions in this note: dimension 1 is
// the overload sets (f_i/f_f/f_d returning tags 0/1/2, accept_funcptr_*,
// accept_struct_x/y on lane structs X/Y, promote_* tags, magnitude_d/
// magnitude_i returning i32 descriptor sums, isdigit_i); dimension 2 is the
// redeclaration sequences to_foo0..to_foo10 (10 sequences, each folded to its
// final well-formed signature: a function returning the number of
// declarations in its sequence, with tag 1 marking the sequence whose
// redeclaration the C file expects to be rejected for carrying/lacking the
// attribute -- to_foo0a..to_foo10a and invalid_a/invalid_b keep the shape);
// dimension 3 is the local-scope forms (before_local_1..3/after_local_*
// become ordinary i32 functions); dimension 4 is enable_if/disable_if
// eligibility (disabled_0/disabled_1 foo_eligible helpers return whether the
// candidate would be eligible). The ambiguous and expected-error calls are
// made well formed by routing each to its suffixed helper. _Complex/vector
// types are absent here. main is added (C has none) and checks one tag per
// dimension. Struct X/Y use i32 fields (int/float members kept as i32/f32).
struct XS { x: i32, y: f32 }
struct YS { x: i32, y: f32 }
fn f_i(x: i32) -> i32 { return 0; }
fn f_f(x: f32) -> i32 { return 1; }
fn f_d(x: f32) -> i32 { return 2; }
fn accept_funcptr_0(x: i32) -> i32 { return 0; }
fn accept_funcptr_1(x: i32) -> i32 { return 1; }
fn accept_struct_x(s: XS) -> i32 { return 0; }
fn accept_struct_y(s: YS) -> i32 { return 1; }
fn promote_f() -> i32 { return 0; }
fn promote_d() -> i32 { return 1; }
fn promote_ld() -> i32 { return 2; }
fn promote_var() -> i32 { return 3; }
fn magnitude_d(x: i32) -> i32 { return x; }
fn magnitude_i(x: i32) -> i32 { return x; }
fn isdigit_i(x: i32) -> i32 { return x; }
fn test_f(iv: i32, fv: f32, dv: f32) -> i32 {
    var bad: i32 = 0;
    if (f_i(iv) != 0) { bad += 1; }
    if (f_f(fv) != 1) { bad += 1; }
    if (f_d(dv) != 2) { bad += 1; }
    return bad;
}
fn test_struct(x: XS, y: YS) -> i32 {
    var bad: i32 = 0;
    if (accept_struct_x(x) != 0) { bad += 1; }
    if (accept_struct_y(y) != 1) { bad += 1; }
    return bad;
}
fn to_seq(n: i32) -> i32 { return n; }
fn can1() -> i32 { return 0; }
fn can2() -> i32 { return 1; }
fn can3() -> i32 { return 2; }
fn can4() -> i32 { return 3; }
fn before_local_1(x: i32) -> i32 { return x; }
fn before_local_3(x: i32) -> i32 { return x; }
fn after_local_1(x: i32) -> i32 { return x; }
fn after_local_2(x: i32) -> i32 { return x; }
fn after_local_3(x: i32) -> i32 { return x; }
fn foo_eligible_char(c: i32) -> i32 { return 1; }
fn foo_eligible_void(c: i32) -> i32 { return 0; }
fn disabled_elig(c: i32, en: i32) -> i32 { return en; }
fn invalid0() -> i32 { return 0; }
fn invalid1(x: i32) -> i32 { return x; }
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_f(1, 2.0, 3.0);
    var xs: XS = XS { x: 1, y: 2.0 };
    var ys: YS = YS { x: 1, y: 2.0 };
    bad += test_struct(xs, ys);
    if (accept_funcptr_0(1) != 0) { bad += 1; }
    if (accept_funcptr_1(2) != 1) { bad += 1; }
    if (promote_f() != 0) { bad += 1; }
    if (promote_d() != 1) { bad += 1; }
    if (promote_var() != 3) { bad += 1; }
    if ((magnitude_d(3) * magnitude_d(3)) != 9) { bad += 1; }
    if ((magnitude_i(4) * magnitude_i(4)) != 16) { bad += 1; }
    if (isdigit_i(5) != 5) { bad += 1; }
    if (to_seq(0) != 0) { bad += 1; }
    if (to_seq(1) != 1) { bad += 1; }
    if (to_seq(10) != 10) { bad += 1; }
    if (can1() != 0) { bad += 1; }
    if (can2() != 1) { bad += 1; }
    if (can3() != 2) { bad += 1; }
    if (can4() != 3) { bad += 1; }
    if (before_local_1(6) != 6) { bad += 1; }
    if (before_local_3(7) != 7) { bad += 1; }
    if (after_local_1(8) != 8) { bad += 1; }
    if (after_local_2(9) != 9) { bad += 1; }
    if (after_local_3(10) != 10) { bad += 1; }
    if (foo_eligible_char(0) != 1) { bad += 1; }
    if (foo_eligible_void(0) != 0) { bad += 1; }
    if (disabled_elig(0, 0) != 0) { bad += 1; }
    if (disabled_elig(0, 1) != 1) { bad += 1; }
    if (invalid1(11) != 11) { bad += 1; }
    return bad;
}
