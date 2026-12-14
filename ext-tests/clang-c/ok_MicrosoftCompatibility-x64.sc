// source: refs/rust/src/llvm-project/clang/test/Sema/MicrosoftCompatibility-x64.c
// tags: sema ms-extensions
// review: ok
// c-note: expected-no-diagnostics upstream: on x64 the stdcall/cdecl calling
// conventions are equivalent. SafeC has no calling-convention specifiers, so
// they are dropped and each declaration is an ordinary fn. main is added for
// the run-mode area.
fn f() -> i32 {
    return 0;
}

fn func_std() -> i32 {
    return 0;
}

fn func_this() -> i32 {
    return 0;
}

fn func_fast() -> i32 {
    return 0;
}

fn main() -> i32 {
    return f() + func_std() + func_this() + func_fast();
}
