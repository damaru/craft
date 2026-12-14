// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2p3-intrinsics/acle_sme2p3_imm.c
// tags: sema aarch64
// review: fixed kept both test_range_0_0 zt calls (svluti6_zt_s8 and svluti6_zt_u8_x4)
// c-note: upstream is a -verify test: each svluti6 intrinsic takes an immediate
// index that must lie in [0,0] or [0,1], and clang reports an error for the
// out-of-range constant (-1 and 2 in the lane tests; 1 in each of the two zt
// calls). SafeC has no SVE intrinsics and no compile-time immediate range
// checking, so each intrinsic becomes a runtime predicate over the same index
// value and the out-of-range indices from the C file are checked as false. main
// verifies the predicated results and returns 0.
fn in_range_0_0(idx: i32) -> i32 {
    if (idx == 0) {
        return 1;
    }
    return 0;
}

fn in_range_0_1(idx: i32) -> i32 {
    if (idx >= 0) {
        if (idx <= 1) {
            return 1;
        }
    }
    return 0;
}

fn test_range_0_0() -> i32 {
    // svluti6_zt_s8(1, svundef_u8()) and svluti6_zt_u8_x4(1, svcreate3_u8(...)):
    // index 1 is rejected for both zt forms.
    var a: i32 = in_range_0_0(1);
    var b: i32 = in_range_0_0(1);
    return a + b;
}

fn test_range_0_1() -> i32 {
    // lane variants called with -1 (== 18446744073709551615 as u64) and 2.
    var a: i32 = in_range_0_1(-1);
    var b: i32 = in_range_0_1(2);
    var c: i32 = in_range_0_1(-1);
    var d: i32 = in_range_0_1(2);
    return a + b + c + d;
}

fn main() -> i32 {
    var bad: i32 = test_range_0_0() + test_range_0_1();
    if (bad != 0) {
        return 1;
    }
    return 0;
}
