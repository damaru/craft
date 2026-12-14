// source: refs/rust/src/llvm-project/clang/test/Sema/arm-mfp8.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects an error for each cast between __mfp8 (an 8-bit
// float type) and unsigned int, because __mfp8 may not be used where an
// arithmetic type is required. SafeC has no __mfp8, so it stands in as
// c_uchar and the two conversions are made well formed (`v as c_uchar` and
// `v as c_uint`), keeping the test's two-function shape while checking clean.
// main is added for the run-mode area.
fn test_cast_from_float(v: c_uint) -> c_uchar {
    return v as c_uchar;
}

fn test_cast_to_int(v: c_uchar) -> c_uint {
    return v as c_uint;
}

fn main() -> i32 {
    return test_cast_to_int(test_cast_from_float(0)) as i32;
}
