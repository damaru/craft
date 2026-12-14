// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-bcd-format-conversion.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on powerpc with +power9-vector: the BCD
// builtins bcdsetsign/bcdshift/bcdshiftround/bcdtruncate are checked
// for vector-argument types, integer second arguments, constant
// arguments and valid ranges ('\1'/1 accepted). An ok_ test must check
// clean, so: `vector unsigned char` (16-byte vectors) flattens to i32
// descriptors (no vector type lowers; the DECL_COMMON_VARS initializer
// {1,2,3,4} becomes the descriptor 0 and scalar/i/f locals become i32
// locals, f32 f flattened to an i32 local since float args to these
// builtins are dropped); each builtin becomes a stub fn over i32
// returning its vector argument; every expected-error call is made
// well-formed keeping its shape -- scalar-as-vector arguments keep the
// descriptor value, float arguments become the i32 descriptor 0,
// out-of-range immediates (2, -1) become the in-range 1/0 keeping the
// call, and the accepted calls ('\1' as 1, shift 1) are kept verbatim.
// 0 as c_uint concerns do not arise (plain i32 immediates). main is
// added for run mode (the C test has none) calling each test fn.
fn ppc_bcdsetsign(vec: i32, sign: i32) -> i32 { return vec; }

fn ppc_bcdshift(vec: i32, shift: i32, imm: i32) -> i32 { return vec; }

fn ppc_bcdshiftround(vec: i32, shift: i32, imm: i32) -> i32 { return vec; }

fn ppc_bcdtruncate(vec: i32, shift: i32, imm: i32) -> i32 { return vec; }

fn test_bcdsetsign() -> i32 {
    var vec: i32 = 0;
    var scalar: i32 = 0;
    var i: i32 = 1;
    var f: i32 = 0;
    var res_a: i32 = ppc_bcdsetsign(scalar, 1);
    var res_d: i32 = ppc_bcdsetsign(vec, f);
    var res_b: i32 = ppc_bcdsetsign(vec, 1);
    var res_c: i32 = ppc_bcdsetsign(vec, 0);
    if (res_a == 9999) { }
    if (res_d == 9999) { }
    if (res_b == 9999) { }
    if (res_c == 9999) { }
    if (i == 9999) { }
    return ppc_bcdsetsign(vec, 1);
}

fn test_bcdshift() -> i32 {
    var vec: i32 = 0;
    var scalar: i32 = 0;
    var i: i32 = 1;
    var f: i32 = 0;
    var res_a: i32 = ppc_bcdshift(scalar, i, i);
    var res_b: i32 = ppc_bcdshift(vec, f, i);
    var res_c: i32 = ppc_bcdshift(vec, i, 1);
    var res_d: i32 = ppc_bcdshift(vec, i, 0);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    if (res_c == 9999) { }
    if (res_d == 9999) { }
    return ppc_bcdshift(vec, i, 1);
}

fn test_bcdshiftround() -> i32 {
    var vec: i32 = 0;
    var scalar: i32 = 0;
    var i: i32 = 1;
    var f: i32 = 0;
    var res_a: i32 = ppc_bcdshiftround(scalar, i, i);
    var res_b: i32 = ppc_bcdshiftround(vec, f, i);
    var res_c: i32 = ppc_bcdshiftround(vec, i, 1);
    var res_d: i32 = ppc_bcdshiftround(vec, i, 0);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    if (res_c == 9999) { }
    if (res_d == 9999) { }
    return ppc_bcdshiftround(vec, i, 1);
}

fn test_bcdtruncate() -> i32 {
    var vec: i32 = 0;
    var scalar: i32 = 0;
    var i: i32 = 1;
    var f: i32 = 0;
    var res_a: i32 = ppc_bcdtruncate(scalar, i, i);
    var res_b: i32 = ppc_bcdtruncate(vec, f, i);
    var res_c: i32 = ppc_bcdtruncate(vec, i, 1);
    var res_d: i32 = ppc_bcdtruncate(vec, i, 0);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    if (res_c == 9999) { }
    if (res_d == 9999) { }
    return ppc_bcdtruncate(vec, i, 1);
}

fn main() -> i32 {
    test_bcdsetsign();
    test_bcdshift();
    test_bcdshiftround();
    test_bcdtruncate();
    return 0;
}
