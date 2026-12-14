// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-bad-intrinsic-pragma.c
// tags: sema riscv
// review: ok
// c-note: upstream expects -Wignored-pragmas warnings for four malformed
// `#pragma clang riscv ...` lines (vvvv, what, int i=12, extra tokens),
// then `#define FOO 0` and `int main(){ return FOO; }`. SafeC has no
// pragma support, so the pragmas are dropped (the warnings are not
// reproduced); FOO becomes an item-level const and main keeps its
// shape returning FOO (0).
const FOO: i32 = 0;

fn main() -> i32 {
    return FOO;
}
