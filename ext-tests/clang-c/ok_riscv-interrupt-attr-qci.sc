// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-interrupt-attr-qci.c
// tags: sema riscv
// review: ok
// c-note: upstream has two branches: CHECK_IR (4 valid qci interrupt
// definitions: foo_nest_interrupt, foo_nest_nest_interrupt,
// foo_nonest_interrupt, foo_nonest_nonest_interrupt) and the #else
// -verify branch expecting errors/warnings for non-string interrupt
// args, unsupported args (qci-est/qci-noest/""), invalid nest/nonest
// combinations, and qci-* without Xqciint (incl. target-attr order
// variants foo_nest_xqciint2/foo_nonest_xqciint2 and the riscv32-only
// foo_*_xqciint pair). SafeC has no attributes, so all interrupt/target
// attributes and their invalid arguments are dropped and every
// declaration keeps its name as a plain fn, merged from both branches
// (CHECK_IR names without suffixes are distinct from #else suffixed
// names; foo_nest/foo_nonest with extension errors keep their shape).
// main added (C has none) and calls every function.
fn foo_nest_interrupt() -> void { }
fn foo_nest_nest_interrupt() -> void { }
fn foo_nonest_interrupt() -> void { }
fn foo_nonest_nonest_interrupt() -> void { }
fn foo1() -> void { }
fn foo_nonest2() -> void { }
fn foo_nest2() -> void { }
fn foo_nest3() -> void { }
fn foo_nonest3() -> void { }
fn foo_nonest4() -> void { }
fn foo_nest4() -> void { }
fn foo_nonest5() -> void { }
fn foo_nest5() -> void { }
fn foo_nest() -> void { }
fn foo_nonest() -> void { }
fn foo_nest_nest() -> void { }
fn foo_nonest_nonest() -> void { }
fn foo_nest_xqciint() -> void { }
fn foo_nonest_xqciint() -> void { }
fn foo_nest_xqciint2() -> void { }
fn foo_nonest_xqciint2() -> void { }

fn main() -> i32 {
    foo_nest_interrupt();
    foo_nest_nest_interrupt();
    foo_nonest_interrupt();
    foo_nonest_nonest_interrupt();
    foo1();
    foo_nonest2();
    foo_nest2();
    foo_nest3();
    foo_nonest3();
    foo_nonest4();
    foo_nest4();
    foo_nonest5();
    foo_nest5();
    foo_nest();
    foo_nonest();
    foo_nest_nest();
    foo_nonest_nonest();
    foo_nest_xqciint();
    foo_nonest_xqciint();
    foo_nest_xqciint2();
    foo_nonest_xqciint2();
    return 0;
}
