// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-unsupported.c
// tags: sema
// review: ok
// c-note: Upstream (-triple mips-linux-gnu, -fsyntax-only -verify) expects
// "function multiversioning is not supported on the current target" for the
// second mips1/mips2 foo version and for the single default bar, on MIPS
// where multiversioning is unsupported. SafeC has no target attribute or
// multiversioning, so the rules are encoded as mv_class(kind) -> 0 ok,
// 2 error, where kind is 0 single version on unsupported target, 1 second
// version / default-only multiversion set on unsupported target; bodies
// become plain stubs. main added (upstream is -fsyntax-only, no main).
fn mv_class(kind: i32) -> i32 {
    if (kind == 1) { return 2; }
    return 0;
}

fn foo() -> i32 { return 0; }
fn bar() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    return bad;
}
