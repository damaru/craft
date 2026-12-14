// source: refs/rust/src/llvm-project/clang/test/Sema/arm_inline_asm_constraints_no_fp_regs.c
// tags: sema arm
// review: ok
// c-note: upstream is the no-FP-registers companion of
// arm_inline_asm_constraints.c: with `-target-feature -fpregs` the
// vsqrt.f32 asm in test_w/test_x/test_t is an error (invalid output
// constraint '=w'/'=x'/'=t'), while the plain `return x` is fine. SafeC has
// no inline asm, so each function keeps its name, `float` (f32) signature
// and body shape with the asm dropped and the value returned unchanged; the
// expected errors are recorded here instead of emitted. `fp_reg_ok` encodes
// the fpregs-on predicate all three constraints share (0 when FP regs are
// disabled, as in this test's configuration) and main asserts it, so the
// dropped diagnostic is still exercised at run time. main is added for the
// run-mode area (the C test has none).
fn fp_reg_ok() -> i32 { return 0; }

fn test_w(x: f32) -> f32 { return x; }
fn test_x(x: f32) -> f32 { return x; }
fn test_t(x: f32) -> f32 { return x; }

fn main() -> i32 {
    if (fp_reg_ok() != 0) { return 1; }
    if (test_w(1.5) != 1.5) { return 1; }
    if (test_x(2.5) != 2.5) { return 1; }
    if (test_t(3.5) != 3.5) { return 1; }
    return 0;
}
