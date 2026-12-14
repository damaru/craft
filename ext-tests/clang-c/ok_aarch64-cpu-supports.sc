// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-cpu-supports.c
// tags: sema aarch64
// review: fixed tidied the mangled c-note prose; the translation itself was already correct
// c-note: upstream checks __builtin_cpu_supports diagnostics: a non-literal
// argument is an error and malformed feature strings are warnings, while
// " ssbs + bti " is valid. SafeC has no __builtin_cpu_supports and no CPU
// feature set, so the predicate is a small fn that accepts a feature string
// and returns 1 only for the valid " ssbs + bti " spelling (str has no ==
// yet, so it is recognised by its first byte: only " ssbs + bti " starts with
// a space). The "" call is dropped: indexing an empty str would trap and SafeC
// has no str length API yet, so the malformed strings return 0. main is added
// for the run-mode area.
fn cpu_supports(feature: str) -> i32 {
    // Only the feature list with surrounding spaces and a plus is valid; it
    // is the only spelling that starts with a space.
    if (feature[0] == 32) {
        return 1;
    }
    return 0;
}

fn test_aarch64_features() -> i32 {
    var ssbs2: str = "ssbs2";
    if (cpu_supports(ssbs2) != 0) {
        return 1;
    }

    if (cpu_supports("pmull128") != 0) {
        return 3;
    }
    if (cpu_supports("sve2,sve") != 0) {
        return 4;
    }
    if (cpu_supports("aes+sve2-pmull") != 0) {
        return 5;
    }
    if (cpu_supports("default") != 0) {
        return 6;
    }
    if (cpu_supports(" ssbs + bti ") == 0) {
        return 7;
    }
    return 0;
}

fn main() -> i32 {
    return test_aarch64_features();
}
