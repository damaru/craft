// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-bf16-ldst-intrinsics.c
// tags: sema aarch64
// review: fixed E401 migration: 1 read-only global `x` became const
// c-note: upstream checks that the bf16 lane load/store intrinsics reject a
// lane index outside the vector width and reject a non-constant lane. SafeC has
// no vector or bfloat16 types, so the vectors become i32 scalars, the pointer
// argument becomes i32 (the pointer is not the point), and each intrinsic is a
// scalar helper returning whether the lane index is in [0, lanes). `x` is the
// non-constant lane from the source. bf16x4 uses 4 lanes and bf16x8 uses 8.
// main is added for the run-mode area.
const x: i32 = 0;

fn lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) {
        return 0;
    }
    if (idx >= lanes) {
        return 0;
    }
    return 1;
}

fn vld1_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vld1q_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vld2_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vld2q_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vld3_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vld3q_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vld4_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vld4q_lane_bf16(src: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vst1_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vst1q_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vst2_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vst2q_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vst3_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vst3q_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }
fn vst4_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 4); }
fn vst4q_lane_bf16(val: i32, idx: i32) -> i32 { return lane_ok(idx, 8); }

fn test_vld1_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld1_lane_bf16(src, -1);
    r = vld1_lane_bf16(src, 4);
    return vld1_lane_bf16(src, x);
}
fn test_vld1q_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld1q_lane_bf16(src, -1);
    r = vld1q_lane_bf16(src, 8);
    return vld1q_lane_bf16(src, x);
}
fn test_vld2_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld2_lane_bf16(src, -1);
    r = vld2_lane_bf16(src, 4);
    return vld2_lane_bf16(src, x);
}
fn test_vld2q_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld2q_lane_bf16(src, -1);
    r = vld2q_lane_bf16(src, 8);
    return vld2q_lane_bf16(src, x);
}
fn test_vld3_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld3_lane_bf16(src, -1);
    r = vld3_lane_bf16(src, 4);
    return vld3_lane_bf16(src, x);
}
fn test_vld3q_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld3q_lane_bf16(src, -1);
    r = vld3q_lane_bf16(src, 8);
    return vld3q_lane_bf16(src, x);
}
fn test_vld4_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld4_lane_bf16(src, -1);
    r = vld4_lane_bf16(src, 4);
    return vld4_lane_bf16(src, x);
}
fn test_vld4q_lane_bf16(ptr: i32, src: i32) -> i32 {
    var r: i32 = vld4q_lane_bf16(src, -1);
    r = vld4q_lane_bf16(src, 8);
    return vld4q_lane_bf16(src, x);
}

fn test_vst1_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst1_lane_bf16(val, -1);
    r = vst1_lane_bf16(val, 4);
    r = vst1_lane_bf16(val, x);
}
fn test_vst1q_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst1q_lane_bf16(val, -1);
    r = vst1q_lane_bf16(val, 8);
    r = vst1q_lane_bf16(val, x);
}
fn test_vst2_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst2_lane_bf16(val, -1);
    r = vst2_lane_bf16(val, 4);
    r = vst2_lane_bf16(val, x);
}
fn test_vst2q_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst2q_lane_bf16(val, -1);
    r = vst2q_lane_bf16(val, 8);
    r = vst2q_lane_bf16(val, x);
}
fn test_vst3_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst3_lane_bf16(val, -1);
    r = vst3_lane_bf16(val, 4);
    r = vst3_lane_bf16(val, x);
}
fn test_vst3q_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst3q_lane_bf16(val, -1);
    r = vst3q_lane_bf16(val, 8);
    r = vst3q_lane_bf16(val, x);
}
fn test_vst4_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst4_lane_bf16(val, -1);
    r = vst4_lane_bf16(val, 4);
    r = vst4_lane_bf16(val, x);
}
fn test_vst4q_lane_bf16(ptr: i32, val: i32) -> void {
    var r: i32 = vst4q_lane_bf16(val, -1);
    r = vst4q_lane_bf16(val, 8);
    r = vst4q_lane_bf16(val, x);
}

fn main() -> i32 {
    return 0;
}
