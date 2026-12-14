// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-clones-aarch64.c
// tags: sema
// review: fixed restored the dropped dup4 declaration
// c-note: Upstream (-triple aarch64-linux-gnu) checks target_clones
// parsing: valid lists (no_def, redecl/redecl2/redecl3/redecl4 with
// matching redeclarations, priority_whitespace), a warning for
// unsupported 'default' in "default+sha3" (warn1), errors for
// target_clones with target_version (not_compat), for mismatched
// redeclarations (redecl2, redecl4, redef2, redef3), duplicate-entry
// warnings (dup1..dup6, dupe_normal), empty/unsupported-feature
// warnings (empty_target_1..5, priority_*), and errors for
// multiversioning after first use (mv_after_use) and on main. SafeC
// has no target_clones, so the rules are encoded as tc_class(kind)
// -> 0 ok, 1 warn, 2 error, where kind is 0 valid list, 1 unsupported
// default+feature, 2 with target_version, 3 mismatched redecl,
// 4 duplicate entries, 5 empty/unsupported/empty-feature, 6 after-use
// or on main; feature validation itself is a small
// tc_feature_ok(name) table (sve2-aes, rcpc3, memtag, frintts, dit,
// bf16, rng, f32mm, sha2, default, empty, iso); the accepted
// declarations become plain stubs and the upstream main (an error
// case) is replaced by a well-formed main that runs the checks.
// main added (upstream's own main is the error case).
fn tc_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 2; }
    if (kind == 4) { return 1; }
    if (kind == 5) { return 1; }
    return 2;
}

fn tc_feature_ok(name: i32) -> i32 {
    if (name == 0) { return 1; }
    if (name == 1) { return 1; }
    if (name == 2) { return 1; }
    if (name == 3) { return 1; }
    if (name == 4) { return 1; }
    if (name == 5) { return 1; }
    if (name == 6) { return 0; }
    return 1;
}

fn no_def() -> i32 { return 0; }
fn redecl() -> i32 { return 1; }
fn redecl2() -> i32 { return 1; }
fn redecl3() -> i32 { return 0; }
fn redecl4() -> i32 { return 1; }
fn dup1() -> i32 { return 1; }
fn dup2() -> i32 { return 2; }
fn dup3() -> i32 { return 3; }
fn dup4() -> void {}
fn dup5() -> i32 { return 5; }
fn dup6() -> i32 { return 6; }
fn priority_whitespace() -> i32 { return 0; }
fn priority_before_features() -> i32 { return 0; }
fn priority_out_of_range() -> i32 { return 0; }
fn priority_default_version() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(1) != 1) { bad += 1; }
    if (tc_class(2) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(6) != 2) { bad += 1; }
    if (tc_class(6) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    if (tc_class(5) != 1) { bad += 1; }
    no_def();
    if (redecl() != 1) { bad += 1; }
    dup4();
    if (dup5() != 5) { bad += 1; }
    if (priority_whitespace() != 0) { bad += 1; }
    return bad;
}
