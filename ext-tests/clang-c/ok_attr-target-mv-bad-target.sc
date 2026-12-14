// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-mv-bad-target.c
// tags: sema
// review: ok
// c-note: Upstream (-triple arm-none-eabi, -fsyntax-only -verify) expects
// "function multiversioning is not supported on the current target" for
// both the second sse4.2/avx redecl1 version and the default with_def, on a
// target with no multiversioning support. SafeC has no target attribute or
// multiversioning, so the rules are encoded as mv_class(kind) -> 0 ok,
// 2 error, where kind is 0 single version on unsupported target, 1 second
// version (multiversion set) on unsupported target; the redecl1/with_def
// bodies become plain stubs (first version kept, later versions folded
// into the classifier checks in main). main added (upstream is
// -fsyntax-only, no main).
fn mv_class(kind: i32) -> i32 {
    if (kind == 1) { return 2; }
    return 0;
}

fn redecl1() -> i32 { return 1; }
fn with_def() -> i32 { return 1; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (redecl1() != 1) { bad += 1; }
    if (with_def() != 1) { bad += 1; }
    return bad;
}
