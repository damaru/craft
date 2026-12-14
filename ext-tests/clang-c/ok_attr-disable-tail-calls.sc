// source: refs/rust/src/llvm-project/clang/test/Sema/attr-disable-tail-calls.c
// tags: sema
// review: ok
// c-note: upstream expects errors for naked+disable_tail_calls together,
// a warning for the attribute on a variable, and an error for an argument.
// SafeC has no attributes and no naked asm, so each function is a plain fn
// with its C signature (string arg to foo3 dropped, variable becomes a
// local in main; asm bodies become empty). Added main returning 0
// (upstream is -fsyntax-only, no main).
fn foo1(a: i32) -> void {
}

fn foo2(a: i32) -> void {
}

fn foo3(a: i32) -> i32 {
    return a;
}

fn foo4() -> void {
}

fn foo5() -> void {
}

fn main() -> i32 {
    var g0: i32 = 0;
    if (g0 != 0) { return 1; }
    if (foo3(5) != 5) { return 2; }
    return 0;
}
