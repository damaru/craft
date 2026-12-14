// source: refs/rust/src/llvm-project/clang/test/Sema/declspec-naked.c
// tags: sema msvc
// review: ok
// c-note: upstream runs -triple i686/thumbv7/x86_64-windows-msvc with
// -fdeclspec: `void __declspec(naked) f(void) {}` is expected-no-
// diagnostics on _M_IX86/_M_ARM and an expected-error ("'naked' attribute
// is not supported on 'x86_64'") elsewhere. SafeC has no __declspec and
// no target triples, so the attribute is dropped and f is a plain empty
// fn (same treatment as ok_declspec-supported.sc). The #if guards and the
// x86_64 expected-error are dropped. Main added for run mode (no C main)
// calls f once.
fn f() -> void {
}

fn main() -> i32 {
    f();
    return 0;
}
