// source: refs/rust/src/llvm-project/clang/test/Sema/attr-coldhot.c
// tags: sema
// review: ok
// c-note: upstream is -verify: hot/cold on variables only warns, and hot+cold
// together (in either order, or across redeclarations) errors as incompatible.
// SafeC has no hot/cold attributes (and no bodiless declarations outside a
// compiler-provided unit), so each function becomes one empty fn, the
// conflicting pairs collapse to a single definition (qux, baz, test1, test2),
// and var1/var2 become plain i32 globals. main is added for run mode; the C
// test has none.
fn foo() -> i32 { return 0; }
fn bar() -> i32 { return 0; }
var var1: i32 = 0;
var var2: i32 = 0;
fn qux() -> i32 { return 0; }
fn baz() -> i32 { return 0; }
fn test1() -> void { }
fn test2() -> void { }
fn main() -> i32 {
    return foo() + bar() + qux() + baz();
}
