// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme-intrinsics/acle_sme_zero.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks three diagnostics: svzero_za takes no arguments (two
// calls wrongly pass one) and svzero_mask_za requires a constant integer. SafeC
// has no SME intrinsics, so both are modelled as plain functions with their C
// signatures and the errant calls are dropped; the valid zero-mask call passes
// a constant. main is added because the C test is -fsyntax-only.
fn svzero_za() -> void {}

fn svzero_mask_za(mask: i32) -> void {}

const ZERO_MASK: i32 = 0;

fn main() -> i32 {
    svzero_za();
    svzero_mask_za(ZERO_MASK);
    return 0;
}
