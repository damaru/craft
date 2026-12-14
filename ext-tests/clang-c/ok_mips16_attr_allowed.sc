// source: refs/rust/src/llvm-project/clang/test/Sema/mips16_attr_allowed.c
// tags: sema
// review: fixed read-only globals a/b became const (E401)
// c-note: upstream (-triple mipsel-linux-gnu -verify) checks the mips16/
// nomips16 attributes on a MIPS target: plain declarations, attribute-
// first and attribute-after-declarator spellings, and repeated
// declarations of foo32__ with conflicting attributes are accepted;
// mips16(1)/nomips16(0)/mips16(1,2)/nomips16(1,2) are expected-errors
// ('attribute takes no arguments') and applying either attribute to
// int globals a/b is an expected-error ('only applies to functions').
// SafeC has no attributes, so every declaration keeps its name as a
// plain fn (the pattern in ok_mips-interrupt-attr.sc): the attribute
// arguments are dropped so foo32a/foo16a/foo32b/foo16b become
// well-formed plain fns, the conflicting foo32__ declarations merge
// into one fn, and the int globals a/b become plain i32 globals. The
// diagnostic rule is encoded as mips16_class(kind) -> 0 error (has
// args, or non-function), 2 ok (plain function), checked in main.
// main is added (upstream has none) and calls every fn.
const a: i32 = 0;
const b: i32 = 0;

fn foo32() -> void { }
fn foo16() -> void { }
fn foo32_() -> void { }
fn foo16_() -> void { }
fn foo32__() -> void { }
fn foo32a() -> void { }
fn foo16a() -> void { }
fn foo32b() -> void { }
fn foo16b() -> void { }
fn mips16_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 0; }
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo32();
    foo16();
    foo32_();
    foo16_();
    foo32__();
    foo32a();
    foo16a();
    foo32b();
    foo16b();
    if (mips16_class(0) != 0) { bad += 1; }
    if (mips16_class(0) != 0) { bad += 1; }
    if (mips16_class(0) != 0) { bad += 1; }
    if (mips16_class(0) != 0) { bad += 1; }
    if (mips16_class(1) != 0) { bad += 1; }
    if (mips16_class(1) != 0) { bad += 1; }
    if (mips16_class(2) != 2) { bad += 1; }
    if (a != 0) { bad += 1; }
    if (b != 0) { bad += 1; }
    return bad;
}
