// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-types-support.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64, no zve32x, -verify) expects one error:
// the riscv_rvv_vector_bits(256) attribute is not supported on targets
// missing 'zve32x'. SafeC has no RVV types and no such attribute, so the
// typedef becomes a well-formed i32 alias (the ok_ file is well formed as
// instructed) and the gating rule is encoded as data: sup(bits) reports 1
// when a nonzero vector-bits request lacks zve32x, 0 otherwise, except
// the bare void case which needs no feature. main added; C has none.
type norvvflag = i32;

fn sup(bits: i32) -> i32 {
    if (bits != 0) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var v: norvvflag = 256;
    if (sup(v) != 1) { bad += 1; }
    if (sup(0) != 0) { bad += 1; }
    return bad;
}
