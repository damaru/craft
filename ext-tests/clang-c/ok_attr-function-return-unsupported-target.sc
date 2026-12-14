// source: refs/rust/src/llvm-project/clang/test/Sema/attr-function-return-unsupported-target.c
// tags: sema s390x
// review: ok
// c-note: upstream expects an "unknown attribute 'function_return' ignored"
// warning for each function, because the s390x target does not support the
// attribute. SafeC has no function_return attribute, so the attributes are
// dropped and each function is an empty fn. main is added for the run-mode
// area; the C test is -fsyntax-only and has no main.
fn x() -> void {}

fn y() -> void {}

fn z() -> void {}

fn w() -> void {}

fn v() -> void {}

fn main() -> i32 {
    x();
    y();
    z();
    w();
    v();
    return 0;
}
