// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-loongarch.c
// tags: sema
// review: fixed restored the dropped bar/foo/plusfeature/minusfeature stubs
// c-note: Upstream (-triple loongarch64-linux-gnu) checks target():
// "default" errors (multiversioning unsupported, bar), "arch=invalid"
// errors, "+div32"/"-div32"/"aaa"/"no-aaa" warn-and-ignore, duplicate
// arch= warns-and-ignores, and unknown tune=la64v1.0 warns. SafeC
// has no target attribute, so the rules are encoded as
// target_class(kind) -> 0 ok, 1 warn-ignore, 2 error, where kind is
// 0 valid arch/tune, 1 default on loongarch, 2 arch=invalid,
// 3 unsupported feature (+div32/-div32/aaa/no-aaa), 4 duplicate
// arch=, 5 unknown tune. Every declaration keeps a plain stub body
// (the warn/error ones drop only the attribute; test_feature etc.
// return 4). main added.
fn target_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 2; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 1; }
    if (kind == 4) { return 1; }
    if (kind == 5) { return 1; }
    return 0;
}

fn bar() -> void {}
fn foo() -> void {}
fn plusfeature() -> void {}
fn minusfeature() -> void {}
fn test_feature() -> i32 { return 4; }
fn test_nofeature() -> i32 { return 4; }
fn test_duplarch() -> i32 { return 4; }
fn test_tune() -> i32 { return 4; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (target_class(1) != 2) { bad += 1; }
    if (target_class(2) != 2) { bad += 1; }
    if (target_class(3) != 1) { bad += 1; }
    if (target_class(3) != 1) { bad += 1; }
    if (target_class(3) != 1) { bad += 1; }
    if (target_class(3) != 1) { bad += 1; }
    if (target_class(4) != 1) { bad += 1; }
    if (target_class(5) != 1) { bad += 1; }
    bar();
    foo();
    plusfeature();
    minusfeature();
    if (test_feature() != 4) { bad += 1; }
    if (test_nofeature() != 4) { bad += 1; }
    if (test_duplarch() != 4) { bad += 1; }
    if (test_tune() != 4) { bad += 1; }
    return bad;
}
