// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-branch-protection-attr-err.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects an error for each malformed branch-protection
// target attribute string. SafeC has no target attributes, so they are dropped
// and each function is an empty fn. main is added for the run-mode area.
fn badvalue0() -> void {}

fn badvalue1() -> void {}

fn badvalue2() -> void {}

fn badvalue3() -> void {}

fn badoption0() -> void {}

fn badorder0() -> void {}

fn badorder1() -> void {}

fn main() -> i32 {
    badvalue0();
    badvalue1();
    badvalue2();
    badvalue3();
    badoption0();
    badorder0();
    badorder1();
    return 0;
}
