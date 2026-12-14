// source: refs/rust/src/llvm-project/clang/test/Sema/rvv-required-features.c
// tags: sema riscv
// review: ok
// c-note: upstream (riscv64 +v +xsfvcp +xsfvqmaccdod +xsfvqmaccqoq,
// expected-no-diagnostics) has 5 wrappers calling intrinsics that all
// succeed with the features enabled. SafeC has no RVV types/intrinsics
// and ptr params do not lower, so all vector types are i32 aliases,
// size_t is usize, int8_t* base and uint64_t scalars are i32 /
// c_ulonglong integer descriptors, literal args 1,1 stay. Wrappers
// keep C signatures (void ones return i32 sentinel 0-affecting value
// for checking; vd-returning ones return descriptors) so main can
// verify them. Headers dropped; main added because C signatures with
// void returns needed values (C had no main). Note upstream
// test_xsfvqmaccdod takes vint32m1_t here (vs m8 in the invalid file).
type vint8m1_t = i32;
type vuint64m8_t = i32;
type vint32m1_t = i32;
type vint8mf2_t = i32;

fn test_vloxei64_v_i8m1(base: i32, bindex: vuint64m8_t, vl: usize) -> vint8m1_t { return base + bindex; }
fn test_vsoxei64_v_i8m1(base: i32, bindex: vuint64m8_t, value: vint8m1_t, vl: usize) -> i32 { return value + bindex; }
fn test_sf_vc_x_se_u64m1(rs1: c_ulonglong, vl: usize) -> i32 { var s: i32 = rs1 as i32; return s + 2; }
fn test_xsfvqmaccdod(vd: vint32m1_t, vs1: vint8m1_t, vs2: vint8m1_t, vl: usize) -> i32 { return vd + vs1 + vs2; }
fn test_xsfvqmaccqoq(vd: vint32m1_t, vs1: vint8m1_t, vs2: vint8mf2_t, vl: usize) -> i32 { return vd + vs2; }

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    var ir: i32 = 9;
    var rs1: c_ulonglong = ir as c_ulonglong;
    if (test_vloxei64_v_i8m1(1, 2, vl) != 3) { bad += 1; }
    if (test_vsoxei64_v_i8m1(0, 2, 5, vl) != 7) { bad += 1; }
    if (test_sf_vc_x_se_u64m1(rs1, vl) != 11) { bad += 1; }
    if (test_xsfvqmaccdod(1, 2, 3, vl) != 6) { bad += 1; }
    if (test_xsfvqmaccqoq(1, 2, 3, vl) != 4) { bad += 1; }
    return bad;
}
