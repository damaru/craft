// source: refs/rust/src/llvm-project/clang/test/Sema/attr-const-pure.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `variable` became const
// c-note: upstream is -verify (C and C++ runs): const/pure attributes warn
// when applied to types, variables, function pointers, or void-returning
// functions, and when combined. SafeC has no const/pure attributes, so they
// are dropped and each case is made well formed: fp1/fp2 become plain
// fn-pointer type aliases, S1/S2 plain structs, `variable` a plain global,
// foo a plain type alias (the `pure typedef` case), func5/func6 plain void
// fns, and func7/func8 collapse to one definition each. The C++-only block
// is dropped (no classes/templates in the C subset). main is added for run
// mode; the C test has none.
fn func1() -> i32 { return 0; }
fn func2() -> i32 { return 0; }
fn func3(x: i32) -> i32 { return 12; }
fn func4(x: i32) -> i32 { return 12; }
type fp1 = () -> i32;
type fp2 = () -> i32;
struct S1 { x: i32 }
struct S2 { x: i32 }
const variable: i32 = 0;
type foo = i32;
fn func5(x: i32) -> void { }
fn func6(x: i32) -> void { }
fn func7() -> i32 { return 0; }
fn func8() -> i32 { return 12; }
fn main() -> i32 {
    var s: S1 = S1 { x: variable };
    return (func3(0) + func4(0) + func8() + s.x) * 0;
}
