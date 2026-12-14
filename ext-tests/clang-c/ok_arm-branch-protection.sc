// source: refs/rust/src/llvm-project/clang/test/Sema/arm-branch-protection.c
// tags: sema arm
// review: ok
// c-note: expected-no-diagnostics upstream. The whole test is sixteen empty
// functions carrying target("arch=...,branch-protection=...") attributes for
// several Arm CPU families. SafeC has no target attributes, so each attribute
// is dropped and every function becomes an empty fn with its C name; f16 is
// renamed f16_ because f16 is reserved for a future primitive. main is added for
// the run-mode area.
fn f1() -> void {}

fn f2() -> void {}

fn f3() -> void {}

fn f4() -> void {}

fn f5() -> void {}

fn f6() -> void {}

fn f7() -> void {}

fn f8() -> void {}

fn f9() -> void {}

fn f10() -> void {}

fn f11() -> void {}

fn f12() -> void {}

fn f13() -> void {}

fn f14() -> void {}

fn f15() -> void {}

fn f16_() -> void {}

fn main() -> i32 {
    f1();
    f2();
    f3();
    f4();
    f5();
    f6();
    f7();
    f8();
    f9();
    f10();
    f11();
    f12();
    f13();
    f14();
    f15();
    f16_();
    return 0;
}
