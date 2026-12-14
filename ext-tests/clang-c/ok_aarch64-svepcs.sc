// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-svepcs.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks the diagnostics of the `aarch64_sve_pcs` calling
// convention attribute (wrong type, arguments, incompatible combinations). SafeC
// has no calling-convention attributes and no function-pointer typedefs of that
// form, so the attributes are dropped, each declaration becomes a plain empty
// fn, and foo2/foo3 keep a single definition after their redeclarations are
// merged. The incompatible-pointer assignment in foo4 is dropped (no such
// calling conventions). main is added for the run-mode area.
fn foo0() -> void {}

fn foo1() -> void {}

fn foo2() -> void {}

fn foo3() -> void {}

fn foo4() -> void {}

fn main() -> i32 {
    foo0();
    foo1();
    foo2();
    foo3();
    foo4();
    return 0;
}
