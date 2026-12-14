// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-interrupt-attr-sifive.c
// tags: sema riscv
// review: ok
// c-note: upstream has two preprocessor branches: CHECK_IR (10 valid
// SiFive-CLIC interrupt definitions checked by FileCheck) and the
// #else -verify branch expecting errors when XSfmclic is disabled,
// errors for >2 arguments, invalid combinations (preemptible+
// supervisor, supervisor+stack-swap), non-string arguments, warnings
// for the unsupported argument "foo", and errors when interrupt
// precedes target. SafeC has no attributes or target features, so
// interrupt/target attrs and their invalid arguments are dropped and
// every declaration keeps its name/signature as a plain fn, merged
// from both branches (the repeated foo15 declarations collapse to one
// fn). The ok_ file is well formed as instructed. main added (C has
// none) and calls every function.
fn foo_stack_swap() -> void { }
fn foo_preemptible() -> void { }
fn foo_stack_swap_preemptible() -> void { }
fn foo_preemptible_stack_swap() -> void { }
fn foo_stack_swap_repeat() -> void { }
fn foo_preemptible_repeat() -> void { }
fn foo_machine_stack_swap() -> void { }
fn foo_stack_swap_machine() -> void { }
fn foo_preemptible_machine() -> void { }
fn foo_machine_preemptible() -> void { }
fn foo15() -> void { }
fn foo16() -> void { }
fn foo17() -> void { }
fn foo24() -> void { }
fn foo27() -> void { }
fn foo28() -> void { }
fn foo29() -> void { }
fn foo30() -> void { }
fn foo31() -> void { }
fn foo32() -> void { }
fn foo_sfmclic_preemptible() -> void { }
fn foo_sfmclic_stack_swap() -> void { }
fn foo_sfmclic_both() -> void { }
fn foo_preemptible_sfmclic() -> void { }
fn fooc_stack_swap_sfmclic() -> void { }
fn foo_both_sfmclic() -> void { }

fn main() -> i32 {
    foo_stack_swap();
    foo_preemptible();
    foo_stack_swap_preemptible();
    foo_preemptible_stack_swap();
    foo_stack_swap_repeat();
    foo_preemptible_repeat();
    foo_machine_stack_swap();
    foo_stack_swap_machine();
    foo_preemptible_machine();
    foo_machine_preemptible();
    foo15();
    foo16();
    foo17();
    foo24();
    foo27();
    foo28();
    foo29();
    foo30();
    foo31();
    foo32();
    foo_sfmclic_preemptible();
    foo_sfmclic_stack_swap();
    foo_sfmclic_both();
    foo_preemptible_sfmclic();
    fooc_stack_swap_sfmclic();
    foo_both_sfmclic();
    return 0;
}
