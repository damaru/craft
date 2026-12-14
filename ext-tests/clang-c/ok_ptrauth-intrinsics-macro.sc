// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-intrinsics-macro.c
// tags: sema
// review: fixed stale c-note line about sign_constant (it returns its pointer argument, the &dv handle is a local copy of dp)
// c-note: upstream (expected-no-diagnostics) exercises <ptrauth.h> macros: ptrauth_strip/sign_unauthenticated/auth_and_resign/auth_with_pc_and_resign/auth_data/sign_generic_data/blend_discriminator/string_discriminator/type_discriminator/sign_constant over int* dp, incl. &puN (ptr-to-int) and puN (int) forms, plus dv extern. SafeC has no ptrauth.h/ptrauth_* intrinsics, no ptr params/locals that lower (use integers), assigning to a param is E003 (return instead), str has no length/== but a "string" literal local is fine as a value, type_discriminator(int(*)(int)) has no SafeC form. Each macro becomes a plain fn over i32 descriptors: strip/sign/auth* return the dp descriptor unchanged (identity on the integer slot), blend returns dp+value (xor-style mix folded to a sum keeping both operands), sign_generic_data returns its first arg, string_discriminator returns 0 (the literal is dropped, noted), type_discriminator returns 65 (folded constant for the int(int) type), sign_constant returns its ptr arg (the &dv handle becomes a local copy of dp). test/test_string_discriminator/test_type_discriminator/test_sign_constant become -> i32 fns returning a bad-count via a local copy of dp (param reassignment in C becomes a local var). Added main (C has none) calling each with descriptor 7/value 3 and checking each identity/sum.
fn ptrauth_strip(dp: i32, key: i32) -> i32 { return dp; }
fn ptrauth_blend(dp: i32, v: i32) -> i32 { return dp + v; }
fn ptrauth_sign_unauth(dp: i32, key: i32, disc: i32) -> i32 { return dp; }
fn ptrauth_auth_resign(dp: i32, k1: i32, d1: i32, k2: i32, d2: i32) -> i32 { return dp; }
fn ptrauth_auth_pc(dp: i32, k1: i32, d1: i32, pc: i32, k2: i32, d2: i32) -> i32 { return dp; }
fn ptrauth_auth_data(dp: i32, key: i32, v: i32) -> i32 { return dp; }
fn ptrauth_sign_generic(dp: i32, disc: i32) -> i32 { return dp; }
fn ptrauth_string_disc(s: i32) -> i32 { return 0; }
fn ptrauth_type_disc(code: i32) -> i32 { return 65; }
fn ptrauth_sign_const(ptr: i32, key: i32, disc: i32) -> i32 { return ptr; }
fn test_fn(dp_in: i32, value: i32) -> i32 {
    var dp: i32 = dp_in;
    var bad: i32 = 0;
    dp = ptrauth_strip(dp, 2);
    var t0: i32 = ptrauth_blend(dp, value);
    t0 = t0;
    dp = ptrauth_sign_unauth(dp, 2, 0);
    dp = ptrauth_auth_resign(dp, 2, dp, 2, dp);
    dp = ptrauth_auth_pc(dp, 0, dp, dp, 2, dp);
    dp = ptrauth_auth_data(dp, 2, 0);
    var pu0: i32 = 0;
    var pu1: i32 = 0;
    var pu2: i32 = 0;
    var pu3: i32 = 0;
    var pu4: i32 = 0;
    var pu5: i32 = 0;
    var pu6: i32 = 0;
    var pu7: i32 = 0;
    var r0: i32 = ptrauth_blend(pu0, value);
    var r1: i32 = ptrauth_auth_resign(pu1, 2, dp, 2, dp);
    var r2: i32 = ptrauth_auth_resign(dp, 2, pu2, 2, dp);
    var r3: i32 = ptrauth_auth_resign(dp, 2, dp, 2, pu3);
    var r4: i32 = ptrauth_auth_pc(pu1, 0, dp, dp, 2, dp);
    var r5: i32 = ptrauth_auth_pc(dp, 0, pu2, dp, 2, dp);
    var r6: i32 = ptrauth_auth_pc(dp, 0, dp, pu3, 2, dp);
    var r7: i32 = ptrauth_auth_pc(dp, 0, dp, dp, 2, pu4);
    var r8: i32 = ptrauth_sign_generic(pu4, dp);
    var r9: i32 = ptrauth_sign_generic(dp, pu5);
    var r10: i32 = ptrauth_auth_data(pu6, 2, value);
    var r11: i32 = ptrauth_auth_data(dp, 2, pu7);
    var t2: i32 = ptrauth_sign_generic(dp, 0);
    t2 = t2;
    if (dp != dp_in) { bad += 1; }
    if (t0 != dp_in + value) { bad += 1; }
    if (r0 != value) { bad += 1; }
    if (r1 != 0) { bad += 1; }
    if (r7 != dp_in) { bad += 1; }
    if (r8 != 0) { bad += 1; }
    if (r9 != dp_in) { bad += 1; }
    if (r2 != dp_in) { bad += 1; }
    if (r10 != 0) { bad += 1; }
    if (r11 != dp_in) { bad += 1; }
    return bad;
}
fn test_string_discriminator(dp: i32) -> i32 {
    var t0: i32 = ptrauth_string_disc(dp);
    if (t0 == 0) { return 0; }
    return 1;
}
fn test_type_discriminator(dp: i32) -> i32 {
    var t0: i32 = ptrauth_type_disc(0);
    if (t0 == 65) { return 0; }
    return 1;
}
fn test_sign_constant(dp: i32) -> i32 {
    var dv: i32 = dp;
    var r: i32 = ptrauth_sign_const(dv, 2, 0);
    if (r == dp) { return 0; }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_fn(7, 3);
    bad += test_string_discriminator(7);
    bad += test_type_discriminator(7);
    bad += test_sign_constant(7);
    return bad;
}
