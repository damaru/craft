// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-riscv.c
// tags: sema
// review: ok
// c-note: Upstream (-triple riscv64-linux-gnu -target-feature +i, -std=c2x)
// expects a redefinition error for rv64g/rv64gc foo (same multiversion
// slot after arch normalisation) and warn-and-ignore for unsupported
// feature strings ("arch=+notafeature", "arch=-notafeature",
// "arch=+zba,zbb" without leading +, "arch=zba" without +). SafeC has no
// target attribute or multiversioning, so the rules are encoded as
// mv_class(kind) -> 0 ok, 1 warn-and-ignore, 2 error, where kind is
// 0 single valid target, 1 unsupported feature string, 2 redefinition of
// same version; accepted bodies become plain stubs. main added (upstream
// is -fsyntax-only, no main).
fn mv_class(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    return 0;
}

fn foo() -> i32 { return 0; }
fn unsupport_feature() -> i32 { return 0; }
fn unsupport_negative_feature() -> i32 { return 0; }
fn without_plus() -> i32 { return 0; }
fn without_plus2() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(2) != 2) { bad += 1; }
    if (mv_class(1) != 1) { bad += 1; }
    if (mv_class(1) != 1) { bad += 1; }
    if (mv_class(1) != 1) { bad += 1; }
    if (mv_class(1) != 1) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (unsupport_feature() != 0) { bad += 1; }
    return bad;
}
