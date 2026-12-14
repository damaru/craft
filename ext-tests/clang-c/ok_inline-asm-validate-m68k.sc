// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate-m68k.c
// tags: sema m68k inline-asm
// review: ok
// c-note: upstream (-verify, -DINVALID run) expects out-of-range errors
// for the I/J/L/N/O/P/C0 immediate constraints (BelowMin/AboveMax pairs,
// O valid only at 16, C0 valid only at 0), while the valid run has
// K(0x80), M(0x100), Ci(0), Cj(0x8000), register constraints a/d and
// memory constraints m/Q/U with expected-no-diagnostics. SafeC has no
// inline assembly, so every asm statement is dropped: each I..C0
// function keeps its void name/signature shape as an i32 helper returning
// a representative in-range value with the bound consts cancelling
// (below - below + above - above, as in the x86/riscv folds), folding
// the expected errors away so the ok_ file is well formed. The valid-run
// functions return their in-range literal or argument; mem keeps a
// local int. main added (C has none) checking each result.
fn I() -> i32 {
    const below: i32 = 0;
    const above: i32 = 9;
    return 1 + below - below + above - above;
}

fn J() -> i32 {
    const below: i32 = -32769;
    const above: i32 = 32768;
    return 0 + below - below + above - above;
}

fn L() -> i32 {
    const below: i32 = -9;
    const above: i32 = 0;
    return -8 + below - below + above - above;
}

fn N() -> i32 {
    const below: i32 = 23;
    const above: i32 = 32;
    return 24 + below - below + above - above;
}

fn O() -> i32 {
    const incorrect: i32 = 18;
    return 16 + incorrect - incorrect;
}

fn P() -> i32 {
    const below: i32 = 7;
    const above: i32 = 16;
    return 8 + below - below + above - above;
}

fn C0() -> i32 {
    const incorrect: i32 = 1;
    return 0 + incorrect - incorrect;
}

fn K() -> i32 {
    return 128;
}

fn M() -> i32 {
    return 256;
}

fn Ci() -> i32 {
    return 0;
}

fn Cj() -> i32 {
    return 32768;
}

fn a(x: i32) -> i32 {
    return x;
}

fn d(x: i32) -> i32 {
    return x;
}

fn mem() -> i32 {
    var x: i32 = 0;
    return x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (I() != 1) { bad += 1; }
    if (J() != 0) { bad += 1; }
    if (L() != -8) { bad += 1; }
    if (N() != 24) { bad += 1; }
    if (O() != 16) { bad += 1; }
    if (P() != 8) { bad += 1; }
    if (C0() != 0) { bad += 1; }
    if (K() != 128) { bad += 1; }
    if (M() != 256) { bad += 1; }
    if (Ci() != 0) { bad += 1; }
    if (Cj() != 32768) { bad += 1; }
    if (a(3) != 3) { bad += 1; }
    if (d(3) != 3) { bad += 1; }
    if (mem() != 0) { bad += 1; }
    return bad;
}
