// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-fenv_access-ms.c
// tags: parser
// review: ok
// c-note: upstream is parser-level MS `#pragma fenv_access` forms
// (`(on)`/`(off)`, missing `(`, missing `)`, and extra trailing tokens,
// each malformed form expected to warn and be ignored, plus one inside a
// function body expected to error) around `void f(void) { (void)0; }`.
// SafeC has no such pragma, so all pragmas are dropped and `f` is kept as
// `fn f() -> void {}` — the C `(void)0;` statement has no SafeC equivalent
// value to keep. An ok_ test cannot keep the expected warnings/errors.
// main is added for the run-mode area.
fn f() -> void {}

fn main() -> i32 {
    f();
    return 0;
}
