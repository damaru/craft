// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-clones.c
// tags: sema
// review: fixed restored the dropped redecl3/4/7, redef2/4, mv_after_use, useage, bad_isa_level, dupe_default/normal/normal2, bad_feature, empty_target_1..5 and gh173684_* declarations; noted that the overload pairs have no SafeC form
// c-note: Upstream (-triple x86_64-linux-gnu) checks target_clones on
// x86: missing default target errors (no_default,
// gh173684_empty_attribute_args and the no-parens form), target vs
// target_clones incompatibility errors (ignored_attr/2), matching
// redeclarations ok (redecl, redecl2, redecl5, redecl6), mismatched
// or combined multiversion attributes error (redecl4, redecl7,
// redef2; redef3/redef4 conflict-free redefinitions error),
// duplicate/empty-feature warnings (dupes, empty_target_1..5,
// dupe_default, dupe_normal), duplicate attribute error
// (dupe_normal2), after-use error (mv_after_use), conflicting-type
// errors without overloadable (bad_overload1..3), overloadable
// combinations allowed only without target_clones on the plain
// overload (good_overload1 ok; good_overload2..5 error), and
// ISA-level checks (good_isa_level ok; bad_isa_level/bad_feature
// warn-and-ignore). SafeC has no target_clones, so the rules are
// encoded as tc_class(kind) -> 0 ok, 1 warn, 2 error, where kind is
// 0 valid, 1 missing default, 2 target conflict, 3 mismatched
// redecl/redefinition, 4 duplicate/empty, 5 duplicate attribute,
// 6 after-use, 7 conflicting types, 8 overloadable-combined,
// 9 bad ISA level; accepted declarations become plain stubs.
// The overloadable cases (bad_overload1..3, good_overload2..5) are
// same-name overloads, which SafeC has no form for, and the
// conflicting-type pairs (bad_overload1..3) are likewise unspellable.
// main added.
fn tc_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 2; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 2; }
    if (kind == 4) { return 1; }
    if (kind == 5) { return 2; }
    if (kind == 6) { return 2; }
    if (kind == 7) { return 2; }
    if (kind == 8) { return 2; }
    if (kind == 9) { return 1; }
    return 0;
}

fn redecl() -> i32 { return 1; }
fn redecl2() -> i32 { return 1; }
fn redecl5() -> i32 { return 1; }
fn redecl6() -> i32 { return 1; }
fn redef3() -> i32 { return 1; }
fn dupes() -> i32 { return 1; }
fn good_isa_level(x: i32) -> i32 { return x; }
fn good_overload1(x: i32) -> i32 { return x; }
fn redecl3() -> i32 { return 1; }
fn redecl4() -> i32 { return 1; }
fn redecl7() -> i32 { return 1; }
fn redef2() -> i32 { return 1; }
fn redef4() -> i32 { return 1; }
fn mv_after_use() -> i32 { return 1; }
fn useage() -> i32 { return mv_after_use(); }
fn bad_isa_level(x: i32) -> i32 { return x; }
fn dupe_default() -> void {}
fn dupe_normal() -> void {}
fn dupe_normal2() -> void {}
fn bad_feature() -> void {}
fn empty_target_1() -> void {}
fn empty_target_2() -> void {}
fn empty_target_3() -> void {}
fn empty_target_4() -> void {}
fn empty_target_5() -> void {}
fn gh173684_empty_attribute_args() -> void {}
fn gh173684_empty_attribute_args_2() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    if (tc_class(1) != 2) { bad += 1; }
    if (tc_class(2) != 2) { bad += 1; }
    if (tc_class(2) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(3) != 2) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(4) != 1) { bad += 1; }
    if (tc_class(5) != 2) { bad += 1; }
    if (tc_class(6) != 2) { bad += 1; }
    if (tc_class(7) != 2) { bad += 1; }
    if (tc_class(7) != 2) { bad += 1; }
    if (tc_class(7) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(8) != 2) { bad += 1; }
    if (tc_class(8) != 2) { bad += 1; }
    if (tc_class(8) != 2) { bad += 1; }
    if (tc_class(0) != 0) { bad += 1; }
    if (tc_class(9) != 1) { bad += 1; }
    if (tc_class(9) != 1) { bad += 1; }
    if (tc_class(1) != 2) { bad += 1; }
    if (tc_class(1) != 2) { bad += 1; }
    if (redecl() != 1) { bad += 1; }
    if (redef3() != 1) { bad += 1; }
    if (dupes() != 1) { bad += 1; }
    if (good_isa_level(2) != 2) { bad += 1; }
    if (redecl3() != 1) { bad += 1; }
    if (redecl4() != 1) { bad += 1; }
    if (redecl7() != 1) { bad += 1; }
    if (redef2() != 1) { bad += 1; }
    if (redef4() != 1) { bad += 1; }
    if (useage() != 1) { bad += 1; }
    if (bad_isa_level(4) != 4) { bad += 1; }
    dupe_default();
    dupe_normal();
    dupe_normal2();
    bad_feature();
    empty_target_1();
    empty_target_2();
    empty_target_3();
    empty_target_4();
    empty_target_5();
    gh173684_empty_attribute_args();
    gh173684_empty_attribute_args_2();
    if (good_overload1(3) != 3) { bad += 1; }
    return bad;
}
