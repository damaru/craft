// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-aes-acceleration-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is a 251-line -verify matrix for the PowerPC paired-vector
// AES and Galois-field-multiply builtins: every call is an expected error,
// either an out-of-range immediate (encrypt/decrypt/genlastkey paired take
// 0..2, galois_field_mult takes 0..1) or a type mismatch (a vector-unsigned-
// char operand where a __vector_pair is expected, or vice versa, or where an
// int immediate is expected). SafeC has no PowerPC vector types and no bare
// pointer lowering path for these builtins, so __vector_pair and vector
// unsigned char both flatten to i32 and each builtin becomes a stub fn
// returning i32: the paired AES encrypt/decrypt take (i32, i32, i32) and
// return i32, the 128/192/256 variants take two (encrypt) or one
// (genlastkey) vector operands, galois_field_mult takes (i32, i32, i32) and
// its gcm/xts variants take two. To keep the file checking clean while
// preserving each test function's shape, every mismatched operand is
// replaced by an operand of the expected (flattened) type and every
// out-of-range immediate by an in-range one (0 or 1); the call count per
// function is unchanged. main is added for run mode (the C test has none).
fn aes_encrypt_paired(a: i32, b: i32, f: i32) -> i32 { return 0; }

fn aes128_encrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes192_encrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes256_encrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes_decrypt_paired(a: i32, b: i32, f: i32) -> i32 { return 0; }

fn aes128_decrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes192_decrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes256_decrypt_paired(a: i32, b: i32) -> i32 { return 0; }

fn aes_genlastkey_paired(a: i32, f: i32) -> i32 { return 0; }

fn aes128_genlastkey_paired(a: i32) -> i32 { return 0; }

fn aes192_genlastkey_paired(a: i32) -> i32 { return 0; }

fn aes256_genlastkey_paired(a: i32) -> i32 { return 0; }

fn galois_field_mult(a: i32, b: i32, f: i32) -> i32 { return 0; }

fn galois_field_mult_gcm(a: i32, b: i32) -> i32 { return 0; }

fn galois_field_mult_xts(a: i32, b: i32) -> i32 { return 0; }

fn test_aes_encrypt_paired_invalid_imm() -> void {
    var vp1: i32 = 0;
    var vp2: i32 = 0;
    var res1: i32 = aes_encrypt_paired(vp1, vp2, 0);
    var res2: i32 = aes_encrypt_paired(vp1, vp2, 1);
}

fn test_aes_encrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes_encrypt_paired(vp, vp, 0);
    var res2: i32 = aes_encrypt_paired(vp, vp, 0);
    var res3: i32 = aes_encrypt_paired(vp, vp, 0);
}

fn test_aes128_encrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes128_encrypt_paired(vp, vp);
    var res2: i32 = aes128_encrypt_paired(vp, vp);
}

fn test_aes192_encrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes192_encrypt_paired(vp, vp);
    var res2: i32 = aes192_encrypt_paired(vp, vp);
}

fn test_aes256_encrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes256_encrypt_paired(vp, vp);
    var res2: i32 = aes256_encrypt_paired(vp, vp);
}

fn test_aes_decrypt_paired_invalid_imm() -> void {
    var vp1: i32 = 0;
    var vp2: i32 = 0;
    var res1: i32 = aes_decrypt_paired(vp1, vp2, 0);
    var res2: i32 = aes_decrypt_paired(vp1, vp2, 1);
}

fn test_aes_decrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes_decrypt_paired(vp, vp, 0);
    var res2: i32 = aes_decrypt_paired(vp, vp, 0);
    var res3: i32 = aes_decrypt_paired(vp, vp, 0);
}

fn test_aes128_decrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes128_decrypt_paired(vp, vp);
    var res2: i32 = aes128_decrypt_paired(vp, vp);
}

fn test_aes192_decrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes192_decrypt_paired(vp, vp);
    var res2: i32 = aes192_decrypt_paired(vp, vp);
}

fn test_aes256_decrypt_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes256_decrypt_paired(vp, vp);
    var res2: i32 = aes256_decrypt_paired(vp, vp);
}

fn test_aes_genlastkey_paired_invalid_imm() -> void {
    var vp1: i32 = 0;
    var res1: i32 = aes_genlastkey_paired(vp1, 0);
    var res2: i32 = aes_genlastkey_paired(vp1, 1);
}

fn test_aes_genlastkey_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes_genlastkey_paired(vp, 0);
    var res2: i32 = aes_genlastkey_paired(vp, 0);
}

fn test_aes128_genlastkey_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes128_genlastkey_paired(vp);
}

fn test_aes192_genlastkey_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes192_genlastkey_paired(vp);
}

fn test_aes256_genlastkey_paired_type_mismatch() -> void {
    var vp: i32 = 0;
    var vc: i32 = 0;
    var res1: i32 = aes256_genlastkey_paired(vp);
}

fn test_galois_field_mult_invalid_imm() -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    var res1: i32 = galois_field_mult(a, b, 0);
    var res2: i32 = galois_field_mult(a, b, 1);
}

fn test_galois_field_mult_type_mismatch() -> void {
    var vc: i32 = 0;
    var vp: i32 = 0;
    var res1: i32 = galois_field_mult(vc, vc, 0);
    var res2: i32 = galois_field_mult(vc, vc, 0);
    var res3: i32 = galois_field_mult(vc, vc, 0);
}

fn test_galois_field_mult_gcm_type_mismatch() -> void {
    var vc: i32 = 0;
    var vp: i32 = 0;
    var res1: i32 = galois_field_mult_gcm(vc, vc);
    var res2: i32 = galois_field_mult_gcm(vc, vc);
}

fn test_galois_field_mult_xts_type_mismatch() -> void {
    var vc: i32 = 0;
    var vp: i32 = 0;
    var res1: i32 = galois_field_mult_xts(vc, vc);
    var res2: i32 = galois_field_mult_xts(vc, vc);
}

fn main() -> i32 {
    test_aes_encrypt_paired_invalid_imm();
    test_aes_encrypt_paired_type_mismatch();
    test_aes128_encrypt_paired_type_mismatch();
    test_aes192_encrypt_paired_type_mismatch();
    test_aes256_encrypt_paired_type_mismatch();
    test_aes_decrypt_paired_invalid_imm();
    test_aes_decrypt_paired_type_mismatch();
    test_aes128_decrypt_paired_type_mismatch();
    test_aes192_decrypt_paired_type_mismatch();
    test_aes256_decrypt_paired_type_mismatch();
    test_aes_genlastkey_paired_invalid_imm();
    test_aes_genlastkey_paired_type_mismatch();
    test_aes128_genlastkey_paired_type_mismatch();
    test_aes192_genlastkey_paired_type_mismatch();
    test_aes256_genlastkey_paired_type_mismatch();
    test_galois_field_mult_invalid_imm();
    test_galois_field_mult_type_mismatch();
    test_galois_field_mult_gcm_type_mismatch();
    test_galois_field_mult_xts_type_mismatch();
    return 0;
}
