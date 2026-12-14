// source: refs/rust/src/llvm-project/clang/test/Sema/mips16_attr_not_allowed.c
// tags: sema
// review: ok
// c-note: upstream (-triple x86_64-unknown-linux-gnu -verify) is the
// negative twin of mips16_attr_allowed.c: on a non-MIPS target the
// mips16/nomips16 attributes are unknown, so both declarations draw an
// expected-warning ('unknown attribute ... ignored') and are otherwise
// accepted as plain functions. SafeC has no attributes, so foo32 and
// foo16 keep their names as plain fns (the pattern in
// ok_mips-interrupt-attr.sc) and the warning rule is encoded as
// mips16_target_class(kind) -> 1 warn-ignored (0 nomips16, 1 mips16 on
// a non-MIPS target), 2 ok otherwise. main is added (upstream has
// none) and calls both fns, checking the class table.
fn foo32() -> void { }
fn foo16() -> void { }

fn mips16_target_class(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 1; }
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo32();
    foo16();
    if (mips16_target_class(0) != 1) { bad += 1; }
    if (mips16_target_class(1) != 1) { bad += 1; }
    if (mips16_target_class(2) != 2) { bad += 1; }
    return bad;
}
