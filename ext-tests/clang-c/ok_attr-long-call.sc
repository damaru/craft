// source: refs/rust/src/llvm-project/clang/test/Sema/attr-long-call.c
// tags: sema mips
// review: fixed E401 migration: 2 read-only globals `a`, `d` became const
// c-note: upstream expects errors for long_call/short_call/far/near with an
// argument and for incompatible far+near / short_call+long_call pairs, and
// warnings for the attributes on a variable. SafeC has no calling-convention
// attributes, so all attributes are dropped: foo1..foo12 are plain empty
// fns (foo2, foo3, foo5, foo6, foo8 and foo12 kept in their well-formed
// shape) and the variable cases collapse to one plain item-level var `a`
// (C redeclares `a` four times with a different attribute each time).
// main is added for the run-mode area; the C test is -fsyntax-only and has
// no main.
fn foo1() -> void {}

fn foo9() -> void {}

fn foo2() -> void {}

fn foo3() -> void {}

const a: i32 = 0;

const d: i32 = 0;

fn foo4() -> void {}

fn foo10() -> void {}

fn foo5() -> void {}

fn foo6() -> void {}

fn foo7() -> void {}

fn foo11() -> void {}

fn foo8() -> void {}

fn foo12() -> void {}

fn main() -> i32 {
    foo1();
    foo9();
    foo2();
    foo3();
    foo4();
    foo10();
    foo5();
    foo6();
    foo7();
    foo11();
    foo8();
    foo12();
    return a + d;
}
