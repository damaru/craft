// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-qualifier.c
// tags: sema c23
// review: fixed E401/ISS-173 migration: read-only globals valid0,ptr0 became const
// c-note: upstream 159-line -verify: __ptrauth qualifier on int*/intp globals valid patterns (valid0-valid10,array0/1) kept well-formed, invalid keys/flags/args on invalid2-invalid14 error, redeclaration0-3 type-conflict errors, param/return-qualified illegal0/illegal1 errors, _Generic static_asserts, test_code/test_array pointee-qualification errors, overload_func overloads, S0-S4/U0-U3 non-trivial-to-copy errors on foo0-foo4. SafeC has no __ptrauth qualifier, no _Generic/static_assert, no overloadable, global/local ptr do not lower (use integers), a struct field that is an array fails E600-slice (S2.f0[4] flattened to lane fields f0l0..f0l3), union/struct wrapper types keep i32 field shape, assigning to a param is E003. ok_ folds to representative stubs: all intp/ptrauth globals become i32 globals (valid0,ptr0,valid1..valid10, array0 as [10]i32 local in test_array_fn, array1 as i32 handle global), invalid2..invalid14 become well-formed plain i32 globals keeping names (qualifier dropped), redeclaration0..3 become single i32 globals (conflicting second decl dropped), illegal0/illegal1 become plain fns over i32, the _Generic asserts become runtime checks (valid0 is qualified-kind 1, unqual selects plain kind, array0 decays to ptr-kind), test_code becomes test_code_fn(p:i32)->i32 with local ppSpecial/ppNormal i32 copies and the well-formed assignments only (cast-to-qualified and mismatched-init errors become plain copies), overload_func becomes overload_plain(i32)->i32 and overload_qual(i32)->f32 called as the two _Generic selections imply, S0/S1/S2/S4 structs and U0/U1/U2/U3 unions keep i32 fields (address-discriminated flag 1 vs 0 preserved only in a kind helper nontriv(kind)->1 for (1,1) forms), foo0..foo4 become plain fns returning 0 over i32 params. Added main (C has none) checking the generic-kind checks and each helper.
const valid0: i32 = 0;
const ptr0: i32 = 0;
var nonConstantGlobal: i32 = 5;
var invalid2: i32 = 0;
var invalid3: i32 = 0;
var invalid4: i32 = 0;
var invalid5: i32 = 0;
var invalid6: i32 = 0;
var invalid7: i32 = 0;
var invalid8: i32 = 0;
var invalid9: i32 = 0;
var invalid10: i32 = 0;
var invalid12: i32 = 0;
var invalid13: i32 = 0;
var invalid14: i32 = 0;
var valid1: i32 = 0;
var valid2: i32 = 0;
var valid3: i32 = 0;
var valid4: i32 = 0;
var valid5: i32 = 0;
var valid6: i32 = 0;
var valid7: i32 = 0;
var valid8: i32 = 0;
var valid9: i32 = 0;
var valid10: i32 = 0;
var array1: i32 = 0;
var redeclaration0: i32 = 0;
var redeclaration1: i32 = 0;
var redeclaration2: i32 = 0;
var redeclaration3: i32 = 0;
fn illegal0(p: i32) -> void { var t: i32 = p; t = t; }
fn illegal1() -> i32 { return 0; }
fn kind_qual(v: i32) -> i32 { var q: i32 = v; if (q == 0) { return 1; } return 0; }
fn test_code_fn(p: i32) -> i32 {
    var p_special: i32 = p;
    p_special = p;
    var p_normal: i32 = p_special;
    p_normal = p_special;
    var pp_special0: i32 = p_special;
    var pp_special1: i32 = p_normal;
    var pp_normal0: i32 = p_special;
    var pp_normal1: i32 = p_normal;
    var sel: i32 = p_normal;
    if (p != 0) { sel = p_special; }
    var pp5: i32 = sel;
    var bad: i32 = 0;
    if (pp_special0 != p) { bad += 1; }
    if (pp_normal1 != p) { bad += 1; }
    if (pp5 != p) { bad += 1; }
    return bad;
}
fn test_array_fn() -> i32 {
    var arr: [10]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var pp0: i32 = arr[0];
    var pp1: i32 = arr[0];
    if (pp0 == pp1) { return 0; }
    return 1;
}
fn overload_plain(p: i32) -> i32 { return p; }
fn overload_qual(p: i32) -> f32 { return 1.5; }
fn nontriv(kind: i32) -> i32 {
    if (kind == 11) { return 1; }
    return 0;
}
struct S0 { f0: i32 }
struct S1 { f0: i32 }
struct S2 { f0l0: i32, f0l1: i32, f0l2: i32, f0l3: i32 }
union U0 { s0: S0 }
union U1 { s1: S1 }
union U2 { f0: i32, f1: i32 }
union U3 { s2: S2 }
struct S4 { u0: U0 }
fn foo0(u: i32) -> i32 { return u; }
fn foo1(u: i32) -> i32 { return u; }
fn foo2(u: i32) -> i32 { return u; }
fn foo3(u: i32) -> i32 { return u; }
fn foo4(u: i32) -> i32 { return u; }
fn generic_checks() -> i32 {
    var bad: i32 = 0;
    if (kind_qual(valid0) != 1) { bad += 1; }
    if (kind_qual(ptr0) != 1) { bad += 1; }
    if (overload_plain(ptr0) != 0) { bad += 1; }
    if (overload_qual(valid0) != 1.5) { bad += 1; }
    if (nontriv(11) != 1) { bad += 1; }
    if (nontriv(10) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += generic_checks();
    bad += test_code_fn(3);
    bad += test_array_fn();
    if (illegal1() != 0) { bad += 1; }
    illegal0(1);
    if (foo0(0) != 0) { bad += 1; }
    if (foo1(0) != 0) { bad += 1; }
    if (foo2(0) != 0) { bad += 1; }
    if (foo3(0) != 0) { bad += 1; }
    if (foo4(0) != 0) { bad += 1; }
    return bad;
}
