// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-pragma-intrinsic.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream is -fsyntax-only -verify -fms-extensions with five RUN
// lines: MSVC's #pragma intrinsic(_InterlockedOr64) before / after / after-use
// / in the same file makes the call expected-no-diagnostics, while the plain
// run (no pragma, and <builtin-system-header.h> pulled in via -isystem) is an
// expected-error "call to undeclared library function '_InterlockedOr64'". An
// ok_ test must check clean, so the USE_PRAGMA_BEFORE configuration is kept:
// the pragma is dropped (SafeC has no #pragma) and the intrinsic becomes a stub
// fn _InterlockedOr64(a, b) -> i64 returning a | b. The #include of
// builtin-system-header.h (which provides the MACRO used by foo) is replaced by
// an explicit stub fn MACRO(a, b) -> void; foo and the MACRO(0, 0) call are kept
// verbatim. main is added, calls foo() and checks _InterlockedOr64(0, 0) == 0;
// the program exits 0.
fn _InterlockedOr64(a: i64, b: i64) -> i64 { return a | b; }

fn MACRO(a: i32, b: i32) -> void { }

fn foo() -> void {
    MACRO(0, 0);
}

fn main() -> i32 {
    foo();
    if (_InterlockedOr64(0, 0) != 0) { return 1; }
    return 0;
}
