// source: refs/rust/src/llvm-project/clang/test/Parser/matrix-type-disabled.c
// tags: parser matrix
// review: ok
// c-note: upstream (matrix types disabled by default) expects the
// #error guard on __has_extension(matrix_types) to fire and the
// dx5x5_t matrix_type(5,5) typedef to draw an expected-error saying to
// pass -fenable-matrix; load_store_double then copies *b to *a.
// SafeC has no matrix_type (use a lane-field struct) and ptr params do
// not lower (i32 handles for the dx5x5_t* params, deref copy becomes a
// lane copy between locals), folding the expected error away so the
// ok_ file is well formed. The __has_extension #error guard has no
// SafeC form and is dropped. main added (C has none).
struct M5x5 { lane0: i32 }

fn load_store_double(a: i32, b: i32) -> i32 {
    var dst: M5x5 = M5x5 { lane0: a };
    var src: M5x5 = M5x5 { lane0: b };
    dst = src;
    return dst.lane0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (load_store_double(0, 9) != 9) { bad += 1; }
    return bad;
}
