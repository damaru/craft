// source: refs/rust/src/llvm-project/clang/test/Sema/arm-interrupt-attr.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks the `interrupt` attribute on arm-none-eabi: the
// argument strings, the two-argument error, and the error when an interrupt
// handler is called directly. SafeC has no attributes, so every declaration
// keeps its name and empty body as a plain void fn. The #ifdef __ARM_FP branch
// is the intervening-fp warning case and the #else branch is the run that
// exercises the interrupt argument forms; both are folded into one list here
// (float_irq plus foo..foo10). The direct call from caller to callee is kept as
// an ordinary call because the interrupt restriction cannot be represented.
// main is added for run mode.
fn float_irq() -> void {
}

fn foo1() -> void {
}

fn foo() -> void {
}

fn foo2() -> void {
}

fn foo3() -> void {
}

fn foo4() -> void {
}

fn foo5() -> void {
}

fn foo6() -> void {
}

fn foo7() -> void {
}

fn foo8() -> void {
}

fn foo9() -> void {
}

fn foo10() -> void {
}

fn callee() -> void {
}

fn caller() -> void {
    callee();
}

fn main() -> i32 {
    float_irq();
    foo1();
    foo();
    foo2();
    foo3();
    foo4();
    foo5();
    foo6();
    foo7();
    foo8();
    foo9();
    foo10();
    caller();
    return 0;
}
