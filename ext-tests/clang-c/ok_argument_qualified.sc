// source: refs/rust/src/llvm-project/clang/test/Parser/argument_qualified.c
// tags: parser
// review: ok
// c-note: expected-no-diagnostics upstream. The C test only checks that a
// `const`-qualified parameter declaration parses; SafeC parameters carry no
// const qualifier, so it is dropped and `x` stays a plain f32. The C file has
// no main, so one is added for the run-mode area.
fn abc(x: f32) -> i32 {
    return 1;
}

fn main() -> i32 {
    return abc(0.0) - 1;
}
