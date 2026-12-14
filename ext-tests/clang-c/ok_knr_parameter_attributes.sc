// source: refs/rust/src/llvm-project/clang/test/Parser/knr_parameter_attributes.c
// tags: parser c99
// review: fixed added the missing main so the file links
// c-note: expected-no-diagnostics upstream. The C test parses a K&R-style
// definition `int g(i) int i __attribute__((__unused__));` and an attributed
// prototype parameter. SafeC has no K&R definitions and no attributes, so both
// are ordinary typed parameter lists and the unused attribute is dropped.
fn f(i: i32) -> i32 {
    return 0;
}

fn g(i: i32) -> i32 {
    return 0;
}

fn main() -> i32 {
    return f(1) + g(2);
}
