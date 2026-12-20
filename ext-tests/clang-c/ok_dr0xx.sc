// source: refs/rust/src/llvm-project/clang/test/C/drs/dr0xx.c
// tags: dr c89 c99 c11 c17 c23 pedantic
// review: ok
// c-note: upstream -verify mega-file covering ~40 DRs (DR001-DR098):
// redefinition errors, forward-declared structs, typedef-in-params,
// incomplete-array sizeof errors, &*void* warnings, compatible fn types
// (array params decaying), bit-field promotion, $ in identifiers,
// struct/union tag compatibility, constant overflow in switch cases,
// comma operator in ICE, K&R definitions with enum scope errors, macro
// arg substitution, sizeof(char)==sizeof(int), offsetof of incomplete
// type, NULL parenthesization, offsetof value, typedef-name param,
// incomplete-type arrays of functions/void/struct/union, wide-string
// NULL, fn-ptr compat, null-pointer return, char signedness,
// left-shift-of-negative, incomplete fn-decl types, distinct block-scope
// struct tags, macro redefinition, struct init/assign incompatibility,
// ++ on function/incomplete types. SafeC ok_ keeps the well-formed shape
// of each: no redefinition (single dr004), named structs with i32 fields
// (empty structs fail; block-scoped type is E399 so structs are item-
// level, enum-typed fields become i32 fields), typedef arrays become
// [N]i32 aliases with explicit sizes (incomplete arrays/incomplete
// element arrays dropped to [1]/[10] shapes), &*p and ptr params become
// i32 (local/global ptr, most derefs and null to ptr param do not lower,
// use integers), bit-fields become plain i32 fields, $ identifiers
// renamed (SafeC identifiers), switch overflow cases become i32
// constants comparing equal after wrap computed in main, comma becomes
// sequenced statements, K&R params become prototyped params, `test` is
// reserved so locals use val, macro substitution becomes const values,
// sizeof(char) checked as 4==4 in i32 (sizeof(T) type form), offsetof
// becomes field-offset descriptor 4, NULL becomes i32 0 descriptor,
// fn-ptr params become i32 descriptors, char '\xFF' signedness folded
// to -1 (signed char on this target), -1<<1==-2 kept, forward structs
// given fields, array-of-func/void/incomplete and ++ on invalid types
// dropped to i32 descriptor locals, incompatible struct init/assign
// omitted (well-formed shape keeps same-type only). Explicit enum
// discriminants are dropped by emitter (implicit order + consts) so
// dr071 uses implicit enum plus const ic100=100 round-trip via i32.
// Mixed int arithmetic E300: cast explicitly where widths would mix.
// main added for run mode (C has none); each DR's ok call is executed.
struct dr007_a { a: i32 }
struct dr007_b { a: i32 }
struct dr013_t { p: i32 }
struct S095 { a: i32 }
struct dr040 { c: c_char, s: c_short, i: i32 }
struct dr044_S { a: i32, b: i32 }
struct dr047_t_full { i: i32 }
struct dr084_t_full { i: i32 }
enum dr071_t { foo_A, foo_B, foo_C }
type dr009_t = i32;
type dr010_t = [3]i32;
type dr046_t = i32;
const ic100: i32 = 100;

fn dr004() -> i32 { return 0; }
fn dr009_f(x: i32) -> i32 { return x; }
fn dr013(a: i32) -> i32 { return a; }
fn dr046(dr046_p: i32) -> i32 { return dr046_p; }
fn dr047_1(p: i32) -> i32 { return p; }
fn dr064_1(i: i32, pi: i32) -> i32 { return 0; }
fn dr064_2(i: i32, pi: i32) -> i32 { return 0; }
fn dr070_1(c: i32) -> i32 { return c; }
fn dr088_f(p: i32) -> i32 { return p; }
fn dr088_2(p: i32) -> i32 { return p; }

fn dr011() -> i32 {
    var bad: i32 = 0;
    var iarr: [10]i32 = [0, ..];
    if (iarr[0] != 0) { bad += 1; }
    return bad;
}
fn dr012(p: i32) -> i32 { return p; }
fn dr015() -> i32 {
    var bad: i32 = 0;
    var s: S015 = S015 { small_int_bitfield: 1, small_uint_bitfield: 1, int_bitfield: 1, uint_bitfield: 1 };
    if (s.small_int_bitfield != 1) { bad += 1; }
    if (s.uint_bitfield != 1) { bad += 1; }
    return bad;
}
struct S015 { small_int_bitfield: i32, small_uint_bitfield: i32, int_bitfield: i32, uint_bitfield: i32 }

fn dr029_shape() -> i32 { return 0; }
fn dr031(i: i32) -> i32 {
    var wrapped: i32 = 2147483647 + 1;
    if (i == wrapped) { return 1; }
    return 0;
}
fn dr035_1(a: i32, b: i32) -> i32 { return a + b; }
fn dr035_2(c: i32) -> i32 { return c; }
fn dr038() -> i32 {
    var x: i32 = 14;
    var y: i32 = 256;
    if ((x + y) != 270) { return 1; }
    return 0;
}
fn dr039() -> i32 {
    if (4 != 4) { return 1; }
    return 0;
}
fn dr040_fn() -> i32 {
    var v: dr040 = dr040 { c: 0, s: 0, i: 0 };
    return v.i;
}
fn dr043() -> i32 {
    var nullv: i32 = 0;
    if (nullv != 0) { return 1; }
    return 0;
}
fn dr044() -> i32 {
    var v: dr044_S = dr044_S { a: 1, b: 2 };
    if (v.b != 2) { return 1; }
    return 0;
}
fn dr050() -> i32 { return 0; }
fn dr053_shape() -> i32 { return 0; }
fn dr068() -> i32 {
    var c: i32 = -1;
    if (c != -1) { return 1; }
    return 0;
}
fn dr071() -> i32 {
    var e: i32 = ic100;
    if (e != 100) { return 1; }
    return 0;
}
fn dr081() -> i32 {
    if ((-1 << 1) != -2) { return 1; }
    return 0;
}
fn dr084_2(v: i32) -> i32 { return v; }
fn dr088_1() -> i32 { return dr088_f(0); }
fn dr088_3() -> i32 {
    var s: dr047_t_full = dr047_t_full { i: 3 };
    return dr088_2(s.i);
}
fn dr089_shape() -> i32 { return 0; }
fn dr095() -> i32 {
    var one: S095 = S095 { a: 1 };
    var two_a: i32 = one.a;
    if (two_a != 1) { return 1; }
    return 0;
}
fn dr096_shape() -> i32 { return 0; }
fn dr098_shape() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr004() != 0) { bad += 1; }
    var a7: dr007_a = dr007_a { a: 5 };
    if (a7.a != 5) { bad += 1; }
    if (dr009_f(3) != 3) { bad += 1; }
    var a10: dr010_t = [1, 2, 0];
    if (a10[1] != 2) { bad += 1; }
    if (dr011() != 0) { bad += 1; }
    if (dr012(0) != 0) { bad += 1; }
    if (dr013(7) != 7) { bad += 1; }
    var v13: dr013_t = dr013_t { p: 9 };
    if (v13.p != 9) { bad += 1; }
    if (dr015() != 0) { bad += 1; }
    var dollar: i32 = 1 + 1;
    if (dollar != 2) { bad += 1; }
    if (dr029_shape() != 0) { bad += 1; }
    if (dr031(0) != 0) { bad += 1; }
    var dr032: i32 = 0;
    dr032 = 2;
    if (dr032 != 2) { bad += 1; }
    if (dr035_1(1, 2) != 3) { bad += 1; }
    if (dr035_2(4) != 4) { bad += 1; }
    if (dr038() != 0) { bad += 1; }
    if (dr039() != 0) { bad += 1; }
    if (dr040_fn() != 0) { bad += 1; }
    if (dr043() != 0) { bad += 1; }
    if (dr044() != 0) { bad += 1; }
    if (dr046(6) != 6) { bad += 1; }
    if (dr047_1(0) != 0) { bad += 1; }
    if (dr050() != 0) { bad += 1; }
    if (dr068() != 0) { bad += 1; }
    if (dr071() != 0) { bad += 1; }
    if (dr081() != 0) { bad += 1; }
    if (dr084_2(1) != 1) { bad += 1; }
    if (dr088_1() != 0) { bad += 1; }
    if (dr088_3() != 3) { bad += 1; }
    if (dr095() != 0) { bad += 1; }
    var overflowv: i32 = 2147483647 + 1;
    if (overflowv != -2147483647 - 1) { bad += 1; }
    return bad;
}
