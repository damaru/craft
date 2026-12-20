// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-interrupt-attr.c
// tags: sema riscv
// review: fixed E401/ISS-173 migration: the struct global test_var keeps var (ISS-181) and its read is in statement-form `unsafe { }`
// c-note: upstream has two preprocessor branches: CHECK_IR (6 valid
// interrupt definitions checked by FileCheck) and the #else -verify
// branch expecting warnings/errors for repeated, non-string, too-many,
// unsupported and mutually exclusive interrupt arguments, a non-void
// return (foo3), a parameter (foo5), and an interrupt attr on a struct
// variable. SafeC has no attributes, so attrs and their invalid
// arguments are dropped and every declaration keeps its name/signature
// as a plain fn, merged from both branches (foo_machine_twice and
// foo_supervisor_twice appear in both, kept once; foo4/foo9
// declarations collapse to their definitions). The struct variable
// `test` is renamed test_var because `test` is reserved. foo3 keeps
// its i32 return, foo5 keeps its i32 parameter. main added (C has none)
// and calls every function.
struct a { b: i32 }
var test_var: a = a { b: 0 };

fn foo_supervisor() -> void { }
fn foo_machine() -> void { }
fn foo_default() -> void { }
fn foo_default2() -> void { }
fn foo_machine_twice() -> void { }
fn foo_supervisor_twice() -> void { }
fn foo6() -> void { }
fn foo7() -> void { }
fn foo3() -> i32 { return 0; }
fn foo5(arg_a: i32) -> void { }
fn foo15() -> void { }
fn foo0() -> void { }
fn foo2() -> void { }
fn foo1() -> void { }
fn foo1b() -> void { }
fn foo1c() -> void { }
fn foo8() -> void { }
fn foo_machine_supervisor() -> void { }
fn foo_supervisor_machine() -> void { }
fn foo4() -> void { }
fn foo9() -> void { }
fn foo11() -> void { }
fn foo12() -> void { }
fn foo13() -> void { }
fn foo14() -> void { }
fn foo_machine_twice2() -> void { }
fn foo_supervisor_supervisor() -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    foo_supervisor();
    foo_machine();
    foo_default();
    foo_default2();
    foo_machine_twice();
    foo_supervisor_twice();
    foo6();
    foo7();
    if (foo3() != 0) { bad += 1; }
    foo5(0);
    foo15();
    foo0();
    foo2();
    foo1();
    foo1b();
    foo1c();
    foo8();
    foo_machine_supervisor();
    foo_supervisor_machine();
    foo4();
    foo9();
    foo11();
    foo12();
    foo13();
    foo14();
    foo_machine_twice2();
    foo_supervisor_supervisor();
    unsafe { return bad + test_var.b; }
}
