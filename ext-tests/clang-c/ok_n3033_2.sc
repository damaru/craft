// source: refs/rust/src/llvm-project/clang/test/C/C23/n3033_2.c
// tags: c23
// review: ok
// c-note: upstream is a single-line -verify file whose only content is the expected-error definition `#define H1(X, ...) X __VA_OPT__(##) __VA_ARGS__` ("'##' cannot appear at start of __VA_OPT__ argument"). There is no program to run. Per the ok_ rule the file is made well formed keeping the shape: the macro is dropped (SafeC has no __VA_OPT__/## preprocessor at all) and replaced by the plain helper its expansion would denote, and main is added (C test has none) returning 0. The expected-error itself has no SafeC diagnostic to mirror.
fn h1_3033(x: i32, rest: i32) -> i32 {
    return x + rest;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (h1_3033(1, 2) != 3) { bad += 1; }
    return bad;
}
