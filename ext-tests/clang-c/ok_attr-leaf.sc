// source: refs/rust/src/llvm-project/clang/test/Sema/attr-leaf.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `var1` became const
// c-note: upstream expects an error for leaf with an argument and a warning
// for leaf on a variable. SafeC has no leaf attribute, so all attributes are
// dropped: f1, f2 and f3 are plain void functions (the erroneous f2 kept in
// its well-formed shape) and the variable `var` becomes a plain item-level
// var named var1 (`var` is a SafeC keyword). main is added for the run-mode
// area; the C test is -fsyntax-only and has no main.
fn f1() -> void {}

fn f2() -> void {}

const var1: i32 = 0;

fn f3() -> void {}

fn main() -> i32 {
    f1();
    f2();
    f3();
    return var1;
}
