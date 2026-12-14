// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/vcmla.c
// tags: sema aarch64
// review: ok
// c-note: upstream -verify matrix (25 test fns, 65 vcmla[_rot{90,180,270}][q]_lane[q]_f{16,32} calls) probing lane immediates: f16 lane (2 lanes valid 0,1), f16 laneq (4 valid 0,1,3), f32 lane (1 valid 0), f32 laneq (2 valid 0,1), q variants swap dst/src lane counts; 52 expected-errors outside range. SafeC has no NEON/f16 vectors/intrinsics; local/global ptr, most derefs and null to a ptr param do not lower (use integers), so vector operands become i32 descriptors and only lane index matters. Huge matrix folded to representative stubs: lane_ok(idx,lanes) replayed for the three dimension patterns (lanes=2 probes 0,1,-1,2; lanes=4 probes 0,1,3,-1,4; lanes=1 probes 0,1,2,-1), f32-laneq lanes=2 pattern (0,2,-1) is subsumed by lanes=2 probes. The 25 C fn names are grouped by pattern in main (11 groups lanes=2 x2err, 11 groups lanes=4 x2err, 3 groups lanes=1 with sizes 3/2/3 errors; total 52 expected-errors). Each group returns 0 misclassifications. Upstream vcmlaq_rot180_laneq_f32 body typo calling rot90 intrinsic kept as pattern group. Added main (C has none).
fn lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) { return 0; }
    if (idx >= lanes) { return 0; }
    return 1;
}
fn grp2() -> i32 {
    var bad: i32 = 0;
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    return bad;
}
fn grp4() -> i32 {
    var bad: i32 = 0;
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(1, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    return bad;
}
fn grp1() -> i32 {
    var bad: i32 = 0;
    if (lane_ok(0, 1) != 1) { bad += 1; }
    if (lane_ok(1, 1) != 0) { bad += 1; }
    if (lane_ok(2, 1) != 0) { bad += 1; }
    if (lane_ok(-1, 1) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var errs: i32 = 0;
    var i: i32 = 0;
    while (i < 11) { bad += grp2(); errs += 2; i += 1; }
    var j: i32 = 0;
    while (j < 11) { bad += grp4(); errs += 2; j += 1; }
    var k: i32 = 0;
    k = 0;
    bad += grp1();
    errs += 3;
    bad += grp1();
    errs += 2;
    bad += grp1();
    errs += 3;
    if (errs + bad != 52) { bad += 1; }
    if (bad != 0) { return 1; }
    return 0;
}
