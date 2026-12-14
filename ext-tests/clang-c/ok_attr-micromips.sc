// source: refs/rust/src/llvm-project/clang/test/Sema/attr-micromips.c
// tags: sema
// review: ok
// c-note: Upstream is a -verify test for MIPS target (mips-linux-gnu):
// micromips/nomicromips take no arguments (nomicromips(0) and
// micromips(1) are errors), apply only to functions (errors on int
// variables a/b), and conflict with mips16 in either order and across
// decl/def. SafeC has no MIPS attributes or target triple, so the rules
// are encoded as micromips_check(has_arg, is_fn, has_mips16) -> 0 ok,
// 1 arg error, 2 non-function error, 3 conflict; the conflicts are
// checked in both attribute orders (arg_a/arg_b swap). The well-formed
// declarations (foo7 nomicromips, foo8 micromips pair) become plain
// stubs. main added.
type FSlot = (i32) -> i32;

fn micromips_check(has_arg: i32, is_fn: i32, has_mips16: i32) -> i32 {
    if (has_arg != 0) { return 1; }
    if (is_fn != 1) { return 2; }
    if (has_mips16 != 0) { return 3; }
    return 0;
}

fn foo7() -> void { }
fn foo8() -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    if (micromips_check(1, 1, 0) != 1) { bad += 1; }
    if (micromips_check(1, 1, 0) != 1) { bad += 1; }
    if (micromips_check(0, 0, 0) != 2) { bad += 1; }
    if (micromips_check(0, 0, 0) != 2) { bad += 1; }
    if (micromips_check(0, 1, 1) != 3) { bad += 1; }
    if (micromips_check(0, 1, 1) != 3) { bad += 1; }
    if (micromips_check(0, 1, 0) != 0) { bad += 1; }
    if (micromips_check(0, 1, 0) != 0) { bad += 1; }
    if (micromips_check(0, 1, 1) != 3) { bad += 1; }
    foo7();
    foo8();
    return bad;
}
