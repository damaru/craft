// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-intrinsic-pragma.c
// tags: sema riscv
// review: ok
// c-note: upstream is the single line `#pragma clang riscv intrinsic
// vector` with expected-no-diagnostics. SafeC has no such pragma and
// no RVV intrinsics to enable, so the pragma is dropped and nothing
// remains to translate. main added (C has none) returning 0.
fn main() -> i32 {
    return 0;
}
