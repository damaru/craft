// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-builtin-cpu-unsupports.c
// tags: sema powerpc
// review: ok
// c-note: upstream expects a warning for each feature string that
// __builtin_cpu_supports does not know on AIX. SafeC has no such builtin, so
// the queries become a helper that reports every one of these AIX-unsupported
// features as absent (0); main keeps the same early-return shape and falls
// through to 0 when none is present.
fn cpu_supports(feature: str) -> i32 {
    return 0;
}

fn main() -> i32 {
    if (cpu_supports("aes") != 0) { return 1; }
    if (cpu_supports("archpmu") != 0) { return 1; }
    if (cpu_supports("htm-nosc") != 0) { return 1; }
    if (cpu_supports("htm-no-suspend") != 0) { return 1; }
    if (cpu_supports("ic_snoop") != 0) { return 1; }
    if (cpu_supports("ieee128") != 0) { return 1; }
    if (cpu_supports("notb") != 0) { return 1; }
    if (cpu_supports("scv") != 0) { return 1; }
    if (cpu_supports("vcrypto") != 0) { return 1; }
    return 0;
}
