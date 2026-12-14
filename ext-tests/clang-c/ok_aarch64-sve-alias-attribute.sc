// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-alias-attribute.c
// tags: sema aarch64
// review: ok
// c-note: expected-no-diagnostics upstream. The C file only checks that
// __attribute__((clang_arm_builtin_alias(__builtin_sve_svabd_n_f64_m))) is
// accepted on a static inline declaration of `nop`. SafeC has no attributes,
// no inline, and no builtin aliases, so the declaration becomes an empty fn
// with the same name. main is added for the run-mode area.
fn nop() -> void {}

fn main() -> i32 {
    nop();
    return 0;
}
