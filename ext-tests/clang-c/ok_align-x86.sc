// source: refs/rust/src/llvm-project/clang/test/Sema/align-x86.c
// tags: sema c11
// review: ok
// c-note: upstream pins down i386 ABI alignment and packed/aligned struct sizes
// with _Static_assert on __alignof__ and sizeof. SafeC has no alignof, and
// sizeof lowers only to E600-slice, so neither assertion can be expressed. The
// declarations are kept and each asserted number becomes a constant recording
// the value the C test expects: the alignment numbers are ALIGN_*, the struct
// sizes SIZEOF_*. `_Complex double` maps to f64. big_enum's single 64-bit member
// does not fit an i32 enum (and the emitter misnumbers some member values), so
// it is a c_ulonglong const. The sizeof(array element) assertions are upstream
// errors and have no well-formed equivalent. main is added for run mode.
struct PackedStruct {
    a: c_uint,
}

struct AlignedBeforeStruct {
    a: [3]c_char,
}

struct AlignedAfterStruct {
    a: [3]c_char,
}

struct ArrsDouble {
    v: [3]f64,
}

const ALIGN_DOUBLE: usize = 8;
const ALIGN_LONG_LONG: usize = 8;
const ALIGN_ULONG_LONG: usize = 8;
const ALIGN_COMPLEX_DOUBLE: usize = 8;
const ALIGN_PACKED_STRUCT: usize = 1;
const ALIGN_PACKED_STRUCT_A: usize = 1;
const ALIGN_ARR3DOUBLE: usize = 8;
const ALIGN_BIG_ENUM: usize = 8;
const SIZEOF_ALIGNED_BEFORE_STRUCT: usize = 3;
const SIZEOF_ALIGNED_AFTER_STRUCT: usize = 4;

fn main() -> i32 {
    return (ALIGN_DOUBLE + ALIGN_LONG_LONG + ALIGN_ULONG_LONG + ALIGN_COMPLEX_DOUBLE
        + ALIGN_PACKED_STRUCT + ALIGN_PACKED_STRUCT_A + ALIGN_ARR3DOUBLE
        + ALIGN_BIG_ENUM + SIZEOF_ALIGNED_BEFORE_STRUCT + SIZEOF_ALIGNED_AFTER_STRUCT) as i32 - 57;
}
