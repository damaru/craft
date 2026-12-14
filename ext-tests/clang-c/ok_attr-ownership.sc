// source: refs/rust/src/llvm-project/clang/test/Sema/attr-ownership.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `f9_` became const
// c-note: upstream is -verify with errors/warnings on almost every line:
// ownership_takes requires an identifier class + an index, ownership_returns
// takes at most 2 args and only on pointer-returning functions, ownership_holds
// needs at least 2 args with in-bounds pointer-parameter indices, takes/holds
// on the same parameter conflict, repeated attributes must agree in class and
// index, and a bare variable gets a warning. SafeC has no ownership_
// attributes, so the valid declarations are kept with base types (returning
// i32 0 for the pointer-returning forms, since local/global ptr does not
// lower; pointer parameters become i32 descriptors), mismatched/conflicting
// repeats collapse to one declaration, and the invalid-attribute cases
// (f1/f2/f3/f5/f9 on a variable/f10/f11/f12/f14 conflict/f15/f19/f20/f21/f22)
// contribute only their base declarations with the bad attribute dropped.
// f16 is reserved (E114), so it is kept as f16_; f22's class name `used` is a
// plain identifier here. main added; C test is -fsyntax-only with no main.
fn f1() -> void {}
fn f2() -> i32 { return 0; }
fn f3() -> void {}
fn f4() -> i32 { return 0; }
fn f5() -> void {}
fn f6() -> void {}
fn f7() -> void {}
fn f8(a: i32, b: i32, k: i32) -> void {}
const f9_: i32 = 0;
fn f10(i: i32) -> void {}
fn f11(i: f32) -> i32 { return 0; }
fn f12(i: f32, k: i32, f: i32, j: i32) -> i32 { return 0; }
fn f13(i: i32, j: i32) -> void {}
fn f14(i: i32, j: i32, k: i32) -> void {}
fn f15(a: i32, b: i32) -> i32 { return 0; }
fn f16_(i: i32, j: i32) -> void {}
fn f17(a: i32) -> void {}
fn f18() -> void {}
fn f19(a: i32) -> i32 { return 0; }
fn f20() -> void {}
fn f21() -> i32 { return 0; }
fn f22(a: i32, b: i32) -> i32 { return 0; }

fn main() -> i32 {
    f1();
    f3();
    f5();
    f6();
    f7();
    f8(0, 0, 0);
    f10(0);
    f13(0, 0);
    f14(0, 0, 0);
    f16_(0, 0);
    f17(0);
    f18();
    f20();
    var bad: i32 = 0;
    if (f2() != 0) { bad += 1; }
    if (f4() != 0) { bad += 1; }
    if (f11(0.0) != 0) { bad += 1; }
    if (f12(0.0, 0, 0, 0) != 0) { bad += 1; }
    if (f15(0, 0) != 0) { bad += 1; }
    if (f19(0) != 0) { bad += 1; }
    if (f21() != 0) { bad += 1; }
    if (f22(0, 0) != 0) { bad += 1; }
    if (f9_ != 0) { bad += 1; }
    return bad;
}
