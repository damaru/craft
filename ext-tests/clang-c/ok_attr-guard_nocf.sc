// source: refs/rust/src/llvm-project/clang/test/Sema/attr-guard_nocf.c
// tags: sema ms-extensions x86
// review: ok
// c-note: upstream's non-Windows branch expects an "unknown attribute
// 'guard' ignored" warning (the whole file is diagnostics-only and the
// well-formed branch needs _WIN32 / ms_abi_triple). SafeC has no guard
// attribute and no __declspec, so the attribute is dropped and the one
// function is kept as a plain empty fn; the Windows-only diagnostic cases
// (attribute on a variable, parameter and typedef, missing/non-identifier/
// multiple/unsupported arguments) have no SafeC form and are omitted.
// main is added for the run-mode area; the C test is -fsyntax-only and has
// no main.
fn testGNUStyleGuardNoCF() -> void {}

fn main() -> i32 {
    testGNUStyleGuardNoCF();
    return 0;
}
