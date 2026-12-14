// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-interrupt-attr-rnmi.c
// tags: sema riscv
// review: ok
// c-note: upstream has two preprocessor branches: CHECK_IR (2 valid
// rnmi interrupt definitions checked by FileCheck) and the #else
// -verify branch expecting errors when Smrnmi is disabled
// (test_rnmi/test_rnmi_rnmi), errors for the invalid combinations
// rnmi+supervisor and rnmi+machine, and a warning for the unsupported
// argument "RNMI". SafeC has no attributes, no target features and no
// interrupt attribute, so attrs and their invalid arguments are
// dropped and every declaration from both branches keeps its
// name/signature as a plain fn (foo_rnmi_interrupt/
// foo_rnmi_rnmi_interrupt kept once); the ok_ file is well formed as
// instructed. main added (C has none) and calls every function.
fn foo_rnmi_interrupt() -> void { }
fn foo_rnmi_rnmi_interrupt() -> void { }
fn test_rnmi() -> void { }
fn test_rnmi_rnmi() -> void { }
fn foo_rnmi_supervisor() -> void { }
fn foo_rnmi_machine() -> void { }
fn test_RNMI() -> void { }

fn main() -> i32 {
    foo_rnmi_interrupt();
    foo_rnmi_rnmi_interrupt();
    test_rnmi();
    test_rnmi_rnmi();
    foo_rnmi_supervisor();
    foo_rnmi_machine();
    test_RNMI();
    return 0;
}
