// source: refs/rust/src/llvm-project/clang/test/Parser/nullability.c
// tags: parser
// review: fixed ISS-173 ptr/ptr2 are only read, so both became item-level const
// c-note: expected-warning upstream ('_Nonnull' is a Clang extension). SafeC
// has no nullability specifiers and a global ptr does not lower, so the two
// _Nonnull int* globals become i32 descriptors (0 is the null value). The
// pragma push/ignored/pop and the __has_feature/__has_extension #error
// checks are dropped: SafeC has no preprocessor feature queries, and the
// feature being always-supported is recorded here. main is added for run
// mode (C has none).
const ptr: i32 = 0;
const ptr2: i32 = 0;

fn main() -> i32 {
    if (ptr != ptr2) {
        return 1;
    }
    return 0;
}
