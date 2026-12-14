// source: refs/rust/src/llvm-project/clang/test/Sema/MicrosoftCompatibility-x86.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream expects an error (a cdecl definition after a stdcall
// declaration). SafeC has no calling-convention specifiers and no redeclaration
// with a different convention, so they are dropped and f is declared once and
// defined once. main is added for the run-mode area.
fn f() -> i32 {
    return 0;
}

fn main() -> i32 {
    return f();
}
