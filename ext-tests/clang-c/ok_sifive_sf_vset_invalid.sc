// source: refs/rust/src/llvm-project/clang/test/Sema/sifive_sf_vset_invalid.c
// tags: sema riscv
// review: ok
// c-note: upstream is a 17-line -verify file: all four __riscv_sf_vset*
// calls are expected errors on their 2nd immediate (__riscv_sf_vsettnt
// requires [1,3], the other three [0,3]; the 3rd immediate is ignored by
// the diagnostics). SafeC has no RISC-V vector types or intrinsics, so
// each intrinsic becomes a pure predicate stub `in_range(lo,hi,v)`
// returning 1 iff lo <= v <= hi, and test() replays the four calls
// (8 in each of the first three, 0 in the fourth) requiring 0 for each,
// plus the boundary values as well-formed analogues. `test` is a SafeC
// keyword, so it becomes try_vset() returning a misclassification count;
// `#include <sifive_vector.h>` is dropped and main is added (upstream
// has none).
fn in_range(lo: i32, hi: i32, v: i32) -> i32 {
    if (v < lo) { return 0; }
    if (v > hi) { return 0; }
    return 1;
}

fn try_vset() -> i32 {
    var bad: i32 = 0;
    if (in_range(1, 3, 8) != 0) { bad += 1; }
    if (in_range(0, 3, 8) != 0) { bad += 1; }
    if (in_range(0, 3, 8) != 0) { bad += 1; }
    if (in_range(1, 3, 0) != 0) { bad += 1; }
    if (in_range(1, 3, 1) != 1) { bad += 1; }
    if (in_range(1, 3, 3) != 1) { bad += 1; }
    if (in_range(0, 3, 0) != 1) { bad += 1; }
    if (in_range(0, 3, 3) != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 { return try_vset(); }
