// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/attr-target-clones.c
// tags: sema powerpc
// review: ok
// c-note: upstream checks multiversioning diagnostics for target_clones (must
// have a default target, cannot combine with target or overloadable, no
// duplicates, unknown CPUs). SafeC has no multiversioning attributes, so they
// are dropped: each function is declared once (the redeclaration pairs become
// one definition) and the marked errors/warnings have no counterpart. main is
// added for the run-mode area.
fn no_default() -> void {}

fn ignored_attr() -> void {}

fn ignored_attr2() -> void {}

fn redecl4() -> i32 {
    return 1;
}

fn redecl7() -> i32 {
    return 1;
}

fn redef2() -> i32 {
    return 1;
}

fn redef3() -> i32 {
    return 1;
}

fn dupes() -> i32 {
    return 1;
}

fn empty_target_1() -> void {}
fn empty_target_2() -> void {}
fn empty_target_3() -> void {}
fn empty_target_4() -> void {}
fn empty_target_5() -> void {}
fn dupe_default() -> void {}
fn dupe_normal() -> void {}
fn dupe_normal2() -> void {}

fn mv_after_use() -> i32 {
    return 1;
}

fn useage() -> i32 {
    return mv_after_use();
}

fn bad_overload1() -> void {}

fn bad_overload2(p: i32) -> void {}

fn bad_overload3() -> void {}

fn good_overload1() -> void {}

fn good_overload2(p: i32) -> void {}

fn good_overload3() -> void {}

fn good_overload4(p: i32) -> void {}

fn good_overload5() -> void {}

fn good_isa_level(p: i32) -> void {}

fn bad_cpu(p: i32) -> void {}

fn gh173684_empty_attribute_args() -> void {}

fn gh173684_empty_attribute_args_2() -> void {}

fn main() -> i32 {
    return useage() - 1;
}
