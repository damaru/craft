// source: refs/rust/src/llvm-project/clang/test/Sema/arm-interrupt-save-fp-attr.c
// tags: sema
// review: fixed c-note: the two __ARM_FP branches do not declare the same fns
// c-note: upstream has two RUN lines: without a VFP unit, `interrupt_save_fp`
// degrades to a plain `interrupt` (a warning) and the file declares only
// `float_irq`; with VFP, the bad argument forms are errors and calling an
// interrupt routine directly is an error. SafeC has no interrupt attributes and
// no VFP, so the attributes are dropped and each declaration becomes an empty
// fn. The with-VFP branch (the larger one, which the guard resolves to) is the
// one kept: foo/foo1..foo10/callee/caller, with `caller` keeping its direct
// call to `callee`. `float_irq` belongs to the no-VFP branch only and is
// dropped with it. main is added for the run-mode area.
fn foo1() -> void {}

fn foo() -> void {}

fn foo2() -> void {}

fn foo3() -> void {}

fn foo4() -> void {}

fn foo5() -> void {}

fn foo6() -> void {}

fn foo7() -> void {}

fn foo8() -> void {}

fn foo9() -> void {}

fn foo10() -> void {}

fn callee() -> void {}

fn caller() -> void {
    callee();
}

fn main() -> i32 {
    caller();
    return 0;
}
