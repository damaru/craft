// source: refs/rust/src/llvm-project/clang/test/Sema/main-no-return-c89-3.c
// tags: sema c89
// review: ok
// c-note: expected-no-diagnostics upstream. The file is just a main returning
// 0, translated directly.
fn main() -> i32 {
    return 0;
}
