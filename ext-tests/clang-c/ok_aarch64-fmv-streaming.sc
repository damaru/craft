// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fmv-streaming.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that target_clones/target_version declarations agree
// on the streaming calling convention; the three bad_mixed_streaming
// redeclarations are errors and the rest are fine. SafeC has no
// multiversioning attributes and no streaming attributes, so they are dropped
// and each group collapses to one fn. The callers keep their calls. main is
// added for the run-mode area.
fn ok_arm_streaming() -> void {}

fn ok_arm_streaming_compatible() -> void {}

fn ok_no_streaming() -> void {}

fn bad_mixed_streaming() -> void {}

fn n_caller() -> void {
    ok_arm_streaming();
    ok_arm_streaming_compatible();
    ok_no_streaming();
    bad_mixed_streaming();
}

fn s_caller() -> void {
    ok_arm_streaming();
    ok_arm_streaming_compatible();
    ok_no_streaming();
    bad_mixed_streaming();
}

fn sc_caller() -> void {
    ok_arm_streaming();
    ok_arm_streaming_compatible();
    ok_no_streaming();
    bad_mixed_streaming();
}

fn main() -> i32 {
    n_caller();
    s_caller();
    sc_caller();
    return 0;
}
