// source: refs/rust/src/llvm-project/clang/test/Sema/no_stack_protector.c
// tags: sema c23
// review: ok
// c-note: expected-no-diagnostics upstream for the function uses. SafeC has
// no attributes, so the three spellings of `no_stack_protector`
// ([[gnu::...]], [[clang::...]], __attribute__((...))) are dropped and each
// declaration is an ordinary fn. The upstream warning (attribute on a
// variable) and error (attribute with an argument) have no SafeC counterpart
// and are not translated. main is added for the run-mode area.
fn test1() -> void {}

fn test2() -> void {}

fn foo() -> void {}

fn main() -> i32 {
    test1();
    test2();
    foo();
    return 0;
}
