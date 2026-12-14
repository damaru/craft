// source: refs/rust/src/llvm-project/clang/test/Sema/missing-dllimport.c
// tags: sema msvc
// review: fixed added the missing main so the test links and runs
// c-note: expected-no-diagnostics upstream: redeclaring foo without dllimport
// after a dllimport declaration must not warn. SafeC has no __declspec, no
// inline and no calling conventions, so both declarations are the same
// function and merge into one definition. main is added (upstream has none).
fn foo() -> i32 {
    return 0;
}

fn main() -> i32 {
    return foo();
}
