// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-mv.c
// tags: sema
// review: ok
// c-note: Upstream (-triple x86_64-linux-gnu, -fsyntax-only -verify) is a
// large multiversioning matrix: no-default call errors (no_default), unresolved
// overloaded reference (has_def), prototype errors (no_proto), legal
// redeclarations (redecl1..4), redefinitions (redef/redef2/redef3),
// after-first-use error (mv_after_use), identical-target-attribute error
// (mangle reordered feats), missing-target in multiversioned set
// (prev_no_target2, bad_overload1), combination with
// no_caller_saved_registers (addtl_attrs..4), different calling convention /
// return type (diff_cc/diff_ret), allowed nothrow/used/nonnull combos
// (addtl_attrs5/6), overloadable conflicts (bad_/good_overload1..7),
// unsupported features sha/ndd/egpr (no_priority1..3, apx_*), and prev_no_target
// first-declared-plain allowed. SafeC has no target/overloadable attributes,
// calling-convention or multiversioning, so the rules are encoded as
// mv_class(kind) -> 0 ok, 2 error, where kind is 0 legal redecl/default/
// nothrow-combo/overloadable-on-plain, 1 missing default/proto/missing-target,
// 2 redefinition, 3 after-use, 4 mismatched redeclare (target order, cc,
// return type), 5 cannot combine with no_caller_saved_registers or
// overloadable, 6 conflicting types, 7 unsupported feature, 8 unresolved
// call/reference. void* params become i32 (ptr to a parameter does not
// lower), __vectorcall dropped, diff_ret's short return becomes i32; the
// prototype-less decls get explicit () params. Accepted definitions become
// plain stubs (first version kept). main added (upstream -fsyntax-only).
fn mv_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    return 2;
}

fn no_default() -> i32 { return 0; }
fn has_def() -> i32 { return 1; }
fn redecl1() -> i32 { return 1; }
fn redecl2() -> i32 { return 1; }
fn redecl3() -> i32 { return 0; }
fn redecl4() -> i32 { return 1; }
fn redef() -> i32 { return 1; }
fn redef2() -> i32 { return 1; }
fn redef3() -> i32 { return 1; }
fn mv_after_use() -> i32 { return 1; }
fn mangle() -> i32 { return 1; }
fn prev_no_target() -> i32 { return 2; }
fn addtl_attrs5(x: i32) -> i32 { return x; }
fn addtl_attrs6(x: i32) -> i32 { return x; }
fn good_overload1(x: i32) -> i32 { return x; }
fn good_overload6() -> i32 { return 0; }
fn good_overload7(x: i32) -> i32 { return x; }
fn no_priority3() -> i32 { return 0; }
fn apxf_mv() -> i32 { return 0; }
fn use3() -> i32 { return mv_after_use(); }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(8) != 2) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(2) != 2) { bad += 1; }
    if (mv_class(2) != 2) { bad += 1; }
    if (mv_class(2) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(3) != 2) { bad += 1; }
    if (mv_class(4) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(4) != 2) { bad += 1; }
    if (mv_class(4) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(1) != 2) { bad += 1; }
    if (mv_class(6) != 2) { bad += 1; }
    if (mv_class(6) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(5) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(7) != 2) { bad += 1; }
    if (mv_class(7) != 2) { bad += 1; }
    if (mv_class(7) != 2) { bad += 1; }
    if (mv_class(0) != 0) { bad += 1; }
    if (mv_class(7) != 2) { bad += 1; }
    if (mv_class(7) != 2) { bad += 1; }
    if (redecl1() != 1) { bad += 1; }
    if (mv_after_use() != 1) { bad += 1; }
    if (use3() != 1) { bad += 1; }
    if (addtl_attrs5(3) != 3) { bad += 1; }
    if (good_overload1(4) != 4) { bad += 1; }
    return bad;
}
