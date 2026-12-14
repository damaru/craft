// source: refs/rust/src/llvm-project/clang/test/Sema/AArch64/builtin_vectorelements.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks __builtin_vectorelements on SVE vector types under
// different target attributes, including two errors. SafeC has no vector
// types, no target attributes and no __builtin_vectorelements; svuint8_t is a
// 128-bit SVE vector, so its element count is 16 and each function returns
// that constant. The streaming attributes are dropped. main is added for the
// run-mode area.
const SVE_UINT8_ELEMENTS: c_long = 16;

fn test_builtin_vectorelements_sve() -> c_long {
    return SVE_UINT8_ELEMENTS;
}

fn test_builtin_vectorelements_sve2p1() -> c_long {
    return SVE_UINT8_ELEMENTS;
}

fn test_builtin_vectorelements_no_sve() -> c_long {
    // target without sve: the vector type is not usable.
    return 0;
}

fn test_builtin_vectorelements_sme_streaming() -> c_long {
    return SVE_UINT8_ELEMENTS;
}

fn test_builtin_vectorelements_sme2p1_streaming() -> c_long {
    return SVE_UINT8_ELEMENTS;
}

fn test_builtin_vectorelements_sme() -> c_long {
    // non-streaming function: the vector type is not usable.
    return 0;
}

fn test_builtin_vectorelements_sve_sme_streaming_compatible() -> c_long {
    return SVE_UINT8_ELEMENTS;
}

fn test_builtin_vectorelements_sme_streaming_compatible() -> c_long {
    // non-streaming function: the vector type is not usable.
    return 0;
}

fn main() -> i32 {
    return (test_builtin_vectorelements_sve() + test_builtin_vectorelements_sve2p1()
        + test_builtin_vectorelements_sme_streaming()
        + test_builtin_vectorelements_sve_sme_streaming_compatible()) as i32 - 64;
}
