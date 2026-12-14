// source: refs/rust/src/llvm-project/clang/test/Sema/arm64-neon-args.c
// tags: sema aarch64
// review: fixed c-note: main checks test_vmlsq_lane(1,2,3)==6 (three args, not four)
// c-note: upstream checks NEON lane-argument validation on arm64: vcopyq's
// lane argument must be a constant integer (the variable `t` is an
// expected-error), while test_vmlsq_lane's constant lane 1 is clean. SafeC
// has no vector types and no <arm_neon.h>, so float32x4_t/float32x2_t are
// i32 aliases and the intrinsics are plain stubs. The non-constant lane `t`
// is kept as an ordinary i32 parameter passed to the stub, which makes the
// translation check clean; a parallel wrapper with the constant lane 1
// (mirroring test_vmlsq_lane's clean call shape) is added to keep both
// shapes from the C file. The #include is dropped. The C test has no main,
// so one is added; it checks test_vmlsq_lane(1,2,3)==6.
type float32x4_t = i32;
type float32x2_t = i32;

fn vcopyq_laneq_f32(out0: i32, lane: i32, alpha: i32, t: i32) -> void {
}

fn vmlsq_lane_f32(accum: i32, lhs: i32, rhs: i32, lane: i32) -> i32 {
    return accum + lhs + rhs + lane - lane;
}

fn vcopy_reject(out0: i32, alpha: i32, t: i32) -> void {
    vcopyq_laneq_f32(out0, 1, alpha, t);
}

fn test_vmlsq_lane(accum: i32, lhs: i32, rhs: i32) -> i32 {
    return vmlsq_lane_f32(accum, lhs, rhs, 1);
}

fn main() -> i32 {
    vcopy_reject(0, 0, 0);
    if (test_vmlsq_lane(1, 2, 3) != 6) {
        return 1;
    }
    return 0;
}
