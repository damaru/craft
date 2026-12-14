// source: refs/rust/src/llvm-project/clang/test/Sema/matrix-col-major-builtin-disable.c
// tags: sema matrix
// review: ok
// c-note: upstream (-fenable-matrix -fmatrix-memory-layout=row-major
// -verify) expects errors for both __builtin_matrix_column_major_load
// and __builtin_matrix_column_major_store under row-major layout.
// SafeC has no matrix_type (use lane-field structs) and no matrix
// builtins and ptr params do not lower (use i32 handles), so sx5x10_t
// becomes struct M5x10 { lane0: i32 }, the float* pointer params become
// i32 handles, the builtins are dropped and both functions return the
// lane value / a count of the dims, folding the expected errors away so
// the ok_ file is well formed. main added (C has none).
struct M5x10 { lane0: i32 }

fn column_major_load(p1: i32) -> i32 {
    var a1: M5x10 = M5x10 { lane0: 5 };
    return a1.lane0;
}

fn column_major_store(m1: i32, p1: i32) -> i32 {
    var m: M5x10 = M5x10 { lane0: m1 };
    return m.lane0 + p1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (column_major_load(0) != 5) { bad += 1; }
    if (column_major_store(1, 2) != 3) { bad += 1; }
    return bad;
}
