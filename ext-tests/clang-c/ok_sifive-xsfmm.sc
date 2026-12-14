// source: refs/rust/src/llvm-project/clang/test/Sema/sifive-xsfmm.c
// tags: sema riscv
// review: ok
// c-note: upstream is a 32-line -verify file with four well-formed calls
// followed by fourteen expected errors on the SiFive XSfmm intrinsics:
// multiple-of-4 checks on the w1/w4 immediate, the [0,15] range on the
// same, the e8/e16/e32+w1/w2 multiple checks, the [3,6] range on the
// generic form's 4th argument, and the twiden-must-be-1-2-or-4 check on
// its 5th. SafeC has no RISC-V vector types or intrinsics, so each
// intrinsic becomes a pure predicate stub returning 1 when its immediate
// satisfies the upstream rule and 0 otherwise, and test() replays every
// call, requiring 1 for the well-formed ones and 0 for the errors.
// Arguments are i32 descriptors: vector operands are ignored (their
// types are the a0/a1/a2/a3 parameters) and the immediates keep their
// positions. `test` is a SafeC keyword, so it becomes try_mm() returning
// a misclassification count; `#include <sifive_vector.h>` is dropped and
// main is added (upstream has none).
fn mm_ok(v: i32) -> i32 {
    if (v % 4 != 0) { return 0; }
    if (v < 0 || v > 15) { return 0; }
    return 1;
}

fn vtzero1_ok(v: i32, m: i32) -> i32 {
    if (v < 0 || v > 15) { return 0; }
    if (v % m != 0) { return 0; }
    return 1;
}

fn vtzero_gen_ok(v: i32, tw: i32) -> i32 {
    if (v < 3 || v > 6) { return 0; }
    if (tw != 1 && tw != 2 && tw != 4) { return 0; }
    return 1;
}

fn try_mm() -> i32 {
    var bad: i32 = 0;
    if (mm_ok(4) != 1) { bad += 1; }
    if (mm_ok(8) != 1) { bad += 1; }
    if (mm_ok(12) != 1) { bad += 1; }
    if (vtzero1_ok(0, 1) != 1) { bad += 1; }

    if (mm_ok(5) != 0) { bad += 1; }
    if (mm_ok(7) != 0) { bad += 1; }
    if (mm_ok(15) != 0) { bad += 1; }
    if (mm_ok(16) != 0) { bad += 1; }
    if (mm_ok(20) != 0) { bad += 1; }
    if (mm_ok(24) != 0) { bad += 1; }
    if (vtzero1_ok(18, 1) != 0) { bad += 1; }
    if (vtzero1_ok(3, 2) != 0) { bad += 1; }
    if (vtzero1_ok(3, 4) != 0) { bad += 1; }
    if (vtzero1_ok(5, 4) != 0) { bad += 1; }
    if (vtzero1_ok(5, 2) != 0) { bad += 1; }
    if (vtzero_gen_ok(7, 1) != 0) { bad += 1; }
    if (vtzero_gen_ok(2, 1) != 0) { bad += 1; }
    if (vtzero_gen_ok(6, 3) != 0) { bad += 1; }
    if (vtzero_gen_ok(6, 5) != 0) { bad += 1; }
    if (vtzero_gen_ok(5, 1) != 1) { bad += 1; }
    if (vtzero_gen_ok(6, 2) != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 { return try_mm(); }
