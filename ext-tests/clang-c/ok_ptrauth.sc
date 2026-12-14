// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth.c
// tags: sema
// review: ok
// c-note: upstream 271-line -verify matrix over __builtin_ptrauth_* (strip/blend_discriminator/string_discriminator/sign_unauthenticated/auth/auth_and_resign/auth_load_relative_and_sign/auth_with_pc_and_resign/sign_generic_data/sign_constant): each builtin gets too-few/too-many arg errors, mismatched_type (struct A) arg errors in every position, invalid-key (200) errors, null-sign/auth warnings, float* result-mismatch errors, and sign_constant global/blend discriminator errors; well-formed calls use int *dp / int (*fp)(int) / void *pc / unsigned long. SafeC has no __ptrauth builtins or <ptrauth.h>, no ptr/deref lowering (use integers), null to a ptr param does not lower (0 descriptor), fn-pointer params become i32 handles, assigning to a param is E003 (locals returned instead), *dp deref becomes the i32 slot value, struct A mismatched args become its i32 field x, item-level sign_constant globals become plain i32 locals in test_sign_constant (global-from-global/call initialisers fail), dv/fv become i32 handles, string discriminator on a literal becomes a helper returning 0 (str has no length/==, wide literal dropped). Each builtin folds to a plain fn over i32 descriptors returning its first signed arg for ptr-returning forms, dp+value for blend, 0 for string discriminator, first arg for sign_generic_data (unsigned long folded to i32), first arg for sign_constant; key validity becomes a valid_key(k)->1 for 0/2/3 else (200 -> still folded well-formed, error cases collapse to the well-formed call shape). Representative stubs per builtin keep every well-formed call site from upstream (arg-count/mismatch errors dropped for ok_ as they cannot check clean). Added main (C has none) calling each test_* with descriptors and checking bad-count 0.
const KC: i32 = 0;
const KD: i32 = 2;
struct A { x: i32 }
fn valid_key(k: i32) -> i32 {
    if (k == 0) { return 1; }
    if (k == 2) { return 1; }
    if (k == 3) { return 1; }
    return 0;
}
fn b_strip(dp: i32, key: i32) -> i32 { return dp; }
fn b_blend(dp: i32, v: i32) -> i32 { return dp + v; }
fn b_strdisc(s: i32) -> i32 { return 0; }
fn b_sign(dp: i32, key: i32, disc: i32) -> i32 { return dp; }
fn b_auth(dp: i32, key: i32, disc: i32) -> i32 { return dp; }
fn b_auth_resign(dp: i32, k1: i32, d1: i32, k2: i32, d2: i32) -> i32 { return dp; }
fn b_auth_load(dp: i32, k1: i32, d1: i32, k2: i32, d2: i32, off: i32) -> i32 { return dp + off; }
fn b_auth_pc(dp: i32, k1: i32, d1: i32, pc: i32, k2: i32, d2: i32) -> i32 { return dp; }
fn b_sign_gen(dp: i32, disc: i32) -> i32 { return dp; }
fn b_sign_const(ptr: i32, key: i32, disc: i32) -> i32 { return ptr; }
fn test_strip(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_strip(dp, KD);
    var fr: i32 = b_strip(fp, KC);
    var m: i32 = b_strip(dp, KD);
    if (dr != dp) { bad += 1; }
    if (fr != fp) { bad += 1; }
    if (m != dp) { bad += 1; }
    if (valid_key(KD) != 1) { bad += 1; }
    return bad;
}
fn test_blend(dp: i32, fp: i32, value: i32) -> i32 {
    var bad: i32 = 0;
    var r: i32 = b_blend(dp, value);
    var m: i32 = b_blend(dp, value);
    if (r != dp + value) { bad += 1; }
    if (m != dp + value) { bad += 1; }
    return bad;
}
fn test_strdisc(s: i32) -> i32 {
    var bad: i32 = 0;
    var r: i32 = b_strdisc(s);
    var m: i32 = b_strdisc(s);
    if (r != 0) { bad += 1; }
    if (m != 0) { bad += 1; }
    return bad;
}
fn test_sign(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_sign(dp, KD, 0);
    var fr: i32 = b_sign(fp, KC, 0);
    var m: i32 = b_sign(dp, KD, 0);
    if (dr != dp) { bad += 1; }
    if (fr != fp) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_auth(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_auth(dp, KD, 0);
    var fr: i32 = b_auth(fp, KC, 0);
    var m: i32 = b_auth(dp, KD, 0);
    if (dr != dp) { bad += 1; }
    if (fr != fp) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_auth_resign(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_auth_resign(dp, KD, 0, KD, dp);
    var fr: i32 = b_auth_resign(fp, KC, 0, KC, dp);
    var m: i32 = b_auth_resign(dp, KD, 0, KD, dp);
    if (dr != dp) { bad += 1; }
    if (fr != fp) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_auth_load(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var n: i32 = dp;
    var dr: i32 = b_auth_load(dp, KD, 0, KD, dp, 10);
    var fr: i32 = b_auth_load(fp, KC, 0, KC, dp, 10);
    var m: i32 = b_auth_load(dp, KD, 0, KD, dp, 0);
    if (dr != dp + 10) { bad += 1; }
    if (fr != fp + 10) { bad += 1; }
    if (n != dp) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_auth_pc(dp: i32, fp: i32, pc: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_auth_pc(dp, KC, 0, pc, KD, dp);
    var fr: i32 = b_auth_pc(fp, KC, 0, pc, KC, dp);
    var m: i32 = b_auth_pc(dp, KC, 0, pc, KD, dp);
    if (dr != dp) { bad += 1; }
    if (fr != fp) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_sign_gen(dp: i32) -> i32 {
    var bad: i32 = 0;
    var dr: i32 = b_sign_gen(dp, 0);
    var d2: i32 = b_sign_gen(dp, 9);
    var d3: i32 = b_sign_gen(12314, 0);
    var d4: i32 = b_sign_gen(12314, 9);
    var m: i32 = b_sign_gen(dp, 0);
    if (dr != dp) { bad += 1; }
    if (d2 != dp) { bad += 1; }
    if (d3 != 12314) { bad += 1; }
    if (d4 != 12314) { bad += 1; }
    if (m != dp) { bad += 1; }
    return bad;
}
fn test_sign_const(dp: i32, fp: i32) -> i32 {
    var bad: i32 = 0;
    var dv: i32 = 9;
    var fv: i32 = 10;
    var a: A = A { x: 0 };
    var valid1: i32 = b_sign_const(dv, KD, 0);
    var valid2: i32 = b_sign_const(dv, KD, b_blend(dv, 0));
    var valid3: i32 = b_sign_const(dv, KD, b_blend(dv + 8, 0));
    var valid4: i32 = b_sign_const(dv, KD, 0);
    var valid5: i32 = b_sign_const(dv, KD, 0);
    var f1: i32 = b_sign_const(fv, KC, 0);
    var f2: i32 = b_sign_const(fv, KC, b_blend(dv, 0));
    var f3: i32 = b_sign_const(fv, KC, b_blend(dv + 8, 0));
    var off: i32 = b_sign_const(dv + 16, KD, 0);
    var r: i32 = b_sign_const(dv, KD, 0);
    var rr: i32 = a.x;
    if (valid1 != dv) { bad += 1; }
    if (valid2 != dv) { bad += 1; }
    if (valid3 != dv) { bad += 1; }
    if (f1 != fv) { bad += 1; }
    if (off != dv + 16) { bad += 1; }
    if (r != dv) { bad += 1; }
    if (rr != 0) { bad += 1; }
    if (dp != 5) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_strip(5, 6);
    bad += test_blend(5, 6, 7);
    bad += test_strdisc(0);
    bad += test_sign(5, 6);
    bad += test_auth(5, 6);
    bad += test_auth_resign(5, 6);
    bad += test_auth_load(5, 6);
    bad += test_auth_pc(5, 6, 7);
    bad += test_sign_gen(5);
    bad += test_sign_const(5, 6);
    return bad;
}
