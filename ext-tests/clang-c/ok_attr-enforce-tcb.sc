// source: refs/rust/src/llvm-project/clang/test/Sema/attr-enforce-tcb.c
// tags: sema
// review: ok
// c-note: upstream is -verify: calls between different enforce_tcb
// domains warn. SafeC has no attributes, so the macros/functions become
// plain fns with the same names and (empty) void shapes and all calls are
// kept in the same bodies; calls that would overflow a domain are kept
// as plain calls (no check exists to fail). foo1's __builtin_clz call is
// dropped (no builtin in SafeC prelude subset used here beyond well-formed
// calls); foo12's typeof trick becomes a plain int local. Added main
// returning 0 (upstream is -fsyntax-only, no main).
fn foo1() -> void {
    foo2();
    foo3();
    foo4();
    foo5();
    foo6();
    foo7();
}

fn foo2() -> void {
}

fn foo3() -> void {
    foo9();
}

fn foo4() -> void {
}

fn foo5() -> void {
    foo2();
    foo3();
    foo4();
}

fn foo6() -> void {
    foo1();
    foo4();
    foo8();
    foo7();
}

fn foo7() -> void {
}

fn foo8() -> void {
}

fn foo9() -> void {
}

fn foo10() -> void {
    foo1();
    foo3();
    foo4();
    foo7();
}

fn foo12() -> void {
    var x: i32 = 0;
    if (x != 0) { }
}

fn main() -> i32 {
    foo3();
    foo5();
    foo12();
    return 0;
}
