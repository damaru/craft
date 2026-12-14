// source: refs/rust/src/llvm-project/clang/test/Sema/artificial.c
// tags: sema
// review: ok
// c-note: upstream -verify: `inline void __attribute__((artificial)) foo(void)`
// accepted, same attribute on non-inline bar warns "'artificial' attribute
// only applies to inline functions". SafeC has no attributes/inline qualifier,
// so both become plain void functions; the warning case is made well-formed
// (ok_ must check clean) by calling both. Attribute dropped is the
// restructuring. main added for run mode; C test is -fsyntax-only.
fn foo() -> i32 { return 1; }
fn bar() -> i32 { return 2; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 1) { bad += 1; }
    if (bar() != 2) { bad += 1; }
    return bad;
}
