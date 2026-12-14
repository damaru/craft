// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2p1-diagnostics.c
// tags: sema aarch64
// review: ok
// c-note: expected-no-diagnostics upstream. The C test only checks that a
// __arm_streaming function taking and returning the SVE type svuint8x2_t is
// accepted under +sme2p1. SafeC has no vector types and no streaming
// attributes, so svuint8x2_t becomes i32 and the function is the identity;
// the attributes are dropped. main is added for the run-mode area.
fn test_sme2p1(x: i32) -> i32 {
    return x;
}

fn main() -> i32 {
    return test_sme2p1(0);
}
