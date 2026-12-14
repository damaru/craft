// source: refs/rust/src/llvm-project/clang/test/Sema/arm-branch-protection-attr-err.c
// tags: sema
// review: ok
// c-note: upstream expects a diagnostic for each malformed
// `target("branch-protection=...")` string. SafeC has no target attributes, so
// they are dropped and each function is an empty fn. main is added for the
// run-mode area.
fn badvalue0() -> void {}

fn badvalue1() -> void {}

fn badvalue2() -> void {}

fn badvalue3() -> void {}

fn badvalue4() -> void {}

fn badoption0() -> void {}

fn badorder0() -> void {}

fn badorder1() -> void {}

fn main() -> i32 {
    badvalue0();
    badvalue1();
    badvalue2();
    badvalue3();
    badvalue4();
    badoption0();
    badorder0();
    badorder1();
    return 0;
}
