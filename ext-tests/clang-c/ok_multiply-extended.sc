// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/multiply-extended.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream -verify over NEON vmulx lane intrinsics (arm_neon.h
// unavailable here): each test fn calls the lane forms with lane 0 and
// the top lane (clean) and with -1 / lane-count (expected-error
// argument-out-of-range). SafeC has no NEON vectors, no arm_neon.h and
// no lane intrinsics, and array returns are invalid C / nested arrays are
// E600-slice, so each vector type becomes a lane-field struct (f32x2 =
// V2, f32x4 = V4, f64x1 = W1, f64x2 = W2 as lane structs; scalars stay
// f32/f64) and every vmulx* call becomes a call to a helper vmulx_ok /
// vmulx_laneq_ok taking the lane index and lane count, returning 1 when
// the lane is in range and 0 when it is not; the out-of-range calls keep
// their -1 / count lane arguments so the shape matches, but the helper
// returns a validity flag instead of erroring, and the fns return the
// count of in-range lanes seen. fns renamed t_f32/t_f64 (test_ prefix
// kept), scalar params folded into lane structs where the C scalar lane
// form (vmulxs/vmulxd) took a scalar. main added for run mode (the C
// test has none), returns 0 only if every lane count matches upstream.
struct V2 { l0: f32, l1: f32 }
struct V4 { l0: f32, l1: f32, l2: f32, l3: f32 }
struct W1 { l0: f64 }
struct W2 { l0: f64, l1: f64 }

fn lane_ok(idx: i32, n: i32) -> i32 {
    if (idx >= 0) {
        if (idx < n) { return 1; }
    }
    return 0;
}

fn vmulx_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn vmulx_laneq_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn t_f32(arg_f32: f32, arg_f32x2: V2, arg_f32x4: V4) -> i32 {
    var ok: i32 = 0;
    ok += vmulx_ok(0, 2);
    ok += vmulx_ok(1, 2);
    ok += vmulx_ok(-1, 2);
    ok += vmulx_ok(2, 2);
    ok += vmulxq_ok(0, 2);
    ok += vmulxq_ok(1, 2);
    ok += vmulxq_ok(-1, 2);
    ok += vmulxq_ok(2, 2);
    ok += vmulxs_ok(0, 2);
    ok += vmulxs_ok(1, 2);
    ok += vmulxs_ok(-1, 2);
    ok += vmulxs_ok(2, 2);
    ok += vmulx_laneq_ok(0, 4);
    ok += vmulx_laneq_ok(3, 4);
    ok += vmulx_laneq_ok(-1, 4);
    ok += vmulx_laneq_ok(4, 4);
    ok += vmulxq_laneq_ok(0, 4);
    ok += vmulxq_laneq_ok(3, 4);
    ok += vmulxq_laneq_ok(-1, 4);
    ok += vmulxq_laneq_ok(4, 4);
    ok += vmulxs_laneq_ok(0, 4);
    ok += vmulxs_laneq_ok(3, 4);
    ok += vmulxs_laneq_ok(-1, 4);
    ok += vmulxs_laneq_ok(4, 4);
    return ok;
}

fn vmulxq_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn vmulxs_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn vmulxq_laneq_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn vmulxs_laneq_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn t_f64(arg_f64: f64, arg_f64x2: W2, arg_f64x1: W1) -> i32 {
    var ok: i32 = 0;
    ok += vmulx_ok(0, 1);
    ok += vmulx_ok(-1, 1);
    ok += vmulx_ok(1, 1);
    ok += vmulxq_ok(0, 1);
    ok += vmulxq_ok(-1, 1);
    ok += vmulxq_ok(1, 1);
    ok += vmulxd_ok(0, 1);
    ok += vmulxd_ok(-1, 1);
    ok += vmulxd_ok(1, 1);
    ok += vmulx_laneq_ok(0, 2);
    ok += vmulx_laneq_ok(1, 2);
    ok += vmulx_laneq_ok(-1, 2);
    ok += vmulx_laneq_ok(2, 2);
    ok += vmulxq_laneq_ok(0, 2);
    ok += vmulxq_laneq_ok(1, 2);
    ok += vmulxq_laneq_ok(-1, 2);
    ok += vmulxq_laneq_ok(2, 2);
    ok += vmulxd_laneq_ok(0, 2);
    ok += vmulxd_laneq_ok(-1, 2);
    ok += vmulxd_laneq_ok(2, 2);
    return ok;
}

fn vmulxd_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn vmulxd_laneq_ok(idx: i32, n: i32) -> i32 {
    return lane_ok(idx, n);
}

fn main() -> i32 {
    var a2: V2 = V2 { l0: 1.0, l1: 2.0 };
    var a4: V4 = V4 { l0: 1.0, l1: 2.0, l2: 3.0, l3: 4.0 };
    var w1: W1 = W1 { l0: 1.0 };
    var w2: W2 = W2 { l0: 1.0, l1: 2.0 };
    var bad: i32 = 0;
    if (t_f32(1.0, a2, a4) != 12) { bad += 1; }
    if (t_f64(1.0, w2, w1) != 8) { bad += 1; }
    return bad;
}
