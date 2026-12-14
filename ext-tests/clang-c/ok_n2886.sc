// source: refs/rust/src/llvm-project/clang/test/C/C23/n2886.c
// tags: conformance c23 c11
// review: fixed a is only read, so it became an item const (E401)
// c-note: upstream is -verify for N2886 (remove ATOMIC_VAR_INIT): it
// includes <stdatomic.h> and writes `_Atomic int a = ATOMIC_VAR_INIT(0);`
// expecting a deprecation warning pre-C23 and an undeclared-identifier
// error in C23/C2y where the macro is removed. SafeC has no _Atomic, no
// <stdatomic.h> and no ATOMIC_VAR_INIT, and an ok_ file must be well
// formed, so the well-formed shape is kept: the declaration is a plain
// item-level `var a: i32 = 0;` (the initialiser value 0 preserved) and the
// diagnostics/warning machinery is dropped. main is added (upstream C has
// none) and returns a-0 check.
const a: i32 = 0;

fn main() -> i32 {
    if (a != 0) { return 1; }
    return 0;
}
