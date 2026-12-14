// source: refs/rust/src/llvm-project/clang/test/Sema/zero_call_used_regs.c
// tags: sema zero-call-used-regs
// review: ok
// c-note: upstream is -verify -fno-builtin with a macro wrapping
// __attribute__((zero_call_used_regs(...))): failure1 (no argument)
// and failure2 (two arguments) are expected-errors (takes one
// argument), failure3 (0) is an expected-error (expected string
// literal), failure4 ("hello") is an expected-warning (argument not
// supported: hello), and success1..success9 with "skip", "used-gpr-arg",
// "used-gpr", "used-arg", "used", "all-gpr-arg", "all-gpr", "all-arg"
// and "all" are accepted. SafeC has no __attribute__((zero_call_used_regs))
// and variadic macros do not exist here, so an ok_ file must be well
// formed while keeping the shape: the attribute and macro are dropped
// everywhere and all 13 functions keep their names as plain void
// functions (the four expected-error/warning forms are made well
// formed, the illegal argument lists removed, not reproduced; the
// argument values are listed in this note). main is added for run
// mode; the C test has none.
fn failure1() -> void { }
fn failure2() -> void { }
fn failure3() -> void { }
fn failure4() -> void { }
fn success1() -> void { }
fn success2() -> void { }
fn success3() -> void { }
fn success4() -> void { }
fn success5() -> void { }
fn success6() -> void { }
fn success7() -> void { }
fn success8() -> void { }
fn success9() -> void { }
fn main() -> i32 {
    failure1();
    failure2();
    failure3();
    failure4();
    success1();
    success2();
    success3();
    success4();
    success5();
    success6();
    success7();
    success8();
    success9();
    return 0;
}
