// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-attribute.c
// tags: sema
// review: ok
// c-note: upstream exercises `#pragma clang attribute push/pop` nesting
// (unmatched pops, `annotate` argument-count errors reported once per
// receiver, conflicting `optnone` vs `always_inline`, bare
// `#pragma clang attribute` forms, and an unterminated push at EOF),
// expecting errors/warnings/notes throughout. SafeC has no attribute
// pragmas or `__attribute__`s, so all pragmas and attributes are dropped
// and every declaration is kept in order: the test5_* and fun* declarations,
// the optnone1/2/3 definitions (the `always_inline` attribute dropped), and
// the trailing `function` declaration, all as ordinary definitions. An ok_
// test cannot keep the expected errors. main is added for the run-mode area.
fn test5_begin() -> void {}

fn test5_1() -> void {}

fn test5_2() -> void {}

fn test5_3() -> void {}

fn optnone1() -> void {}

fn optnone2() -> void {}

fn optnone3() -> void {}

fn fun() -> void {}

fn fun2() -> void {}

fn fun3() -> void {}

fn function() -> void {}

fn main() -> i32 {
    test5_begin();
    test5_1();
    test5_2();
    test5_3();
    optnone1();
    optnone2();
    optnone3();
    fun();
    fun2();
    fun3();
    function();
    return 0;
}
