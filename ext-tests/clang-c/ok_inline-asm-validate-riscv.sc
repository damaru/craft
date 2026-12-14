// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate-riscv.c
// tags: sema riscv inline-asm
// review: ok
// c-note: upstream (-verify, riscv32/riscv64) is an inline-asm constraint
// validation matrix: I/J/K immediate ranges (BelowMin/AboveMax and the
// in-range values), test_s with void-typed inputs for "s"/"S", and
// test_clobber_conflict with a register variable x10 clobbered by x10/a0.
// SafeC has no inline assembly and no register variables, so every asm
// statement is dropped: the functions keep their signatures (I/J/K take
// and return the i32 argument to avoid assigning to a parameter, E003),
// the static const bound locals become ordinary const locals summed into
// the return value so the shape is exercised, test_s becomes an i32
// returning its argument (the void asm operand cannot be kept), and
// test_clobber_conflict becomes an empty void fn (the register variable
// and clobber lists have no SafeC form). Upstream expected-errors are
// thus folded away and the ok_ file is well formed; main added (C has
// none) calling each function with in-range/edge arguments.
fn I(i: i32) -> i32 {
    const below: i32 = -2049;
    const above: i32 = 2048;
    return i + below - below + above - above;
}

fn J(j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 1;
    return j + below - below + above - above;
}

fn K(k: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 32;
    return k + below - below + above - above;
}

fn test_s(i: i32) -> i32 {
    return i;
}

fn test_clobber_conflict() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (I(0) != 0) { bad += 1; }
    if (J(1) != 1) { bad += 1; }
    if (K(2) != 2) { bad += 1; }
    if (test_s(3) != 3) { bad += 1; }
    test_clobber_conflict();
    return bad;
}
