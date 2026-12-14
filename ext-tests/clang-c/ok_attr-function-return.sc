// source: refs/rust/src/llvm-project/clang/test/Sema/attr-function-return.c
// tags: sema x86
// review: fixed E401 migration: 1 read-only global `c` became const
// c-note: upstream expects warnings for the unsupported thunk/thunk-inline
// and invalid arguments, errors for the non-string and missing arguments,
// and a warning for the attribute on a variable. SafeC has no
// function_return attribute, so every attribute is dropped: the six
// functions are plain empty fns (the error cases a and b kept in their
// well-formed shape) and the variable becomes a plain item-level var.
// main is added for the run-mode area; the C test is -fsyntax-only and has
// no main.
fn x() -> void {}

fn y() -> void {}

fn z() -> void {}

fn w() -> void {}

fn v() -> void {}

fn a() -> void {}

fn b() -> void {}

const c: i32 = 0;

fn main() -> i32 {
    x();
    y();
    z();
    w();
    v();
    a();
    b();
    return c;
}
