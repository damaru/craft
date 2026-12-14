// source: refs/rust/src/llvm-project/clang/test/Sema/attr-mode-enums.c
// tags: sema
// review: ok
// c-note: Upstream checks mode() on enums: vector modes (V4QI, V8HI,
// V2SI, V4DI) are rejected with an error plus a deprecation warning on
// both typedef forms and on variables v1/v2, incomplete enums (X, Y)
// cannot declare variables, and scalar modes (QI/HI) on incomplete
// enums and on EnumType complete them (a3..a12). SafeC has no mode
// attribute and no incomplete enums, so the rules are encoded as two
// classifiers: mode_enum_class(mode) -> 0 incomplete-error, 1 vector
// error+warn, 2 scalar ok, where mode is 0 none, 1 QI, 2 HI, 3 V4QI,
// 4 V8HI, 5 V2SI, 6 V4DI; and var_on_incomplete(mode) -> 0 error, 1 ok.
// The C main (which only exercises the declarations and returns 0) is
// kept; its local typedefs become top-level enums (a block-scoped type
// item is E399) and enum variables become i32 locals (enum-typed
// locals/fields do not lower reliably), checking the class counts:
// 6 vector rejections upstream, 10 mode-completed uses.
enum EnumType { E4 }
enum CompleteY { A1, B1 }
enum CompleteType3 { A1b, B1b }
enum CompleteType4 { A2, B2 }
enum CompleteType5 { A3, B3 }
enum CompleteY2 { A4, B4 }

fn mode_enum_class(mode: i32) -> i32 {
    if (mode == 0) { return 0; }
    if (mode == 1) { return 2; }
    if (mode == 2) { return 2; }
    return 1;
}

fn var_on_incomplete(mode: i32) -> i32 {
    if (mode == 0) { return 0; }
    return 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (mode_enum_class(3) != 1) { bad += 1; }
    if (mode_enum_class(4) != 1) { bad += 1; }
    if (mode_enum_class(5) != 1) { bad += 1; }
    if (mode_enum_class(6) != 1) { bad += 1; }
    if (mode_enum_class(3) != 1) { bad += 1; }
    if (mode_enum_class(4) != 1) { bad += 1; }
    if (mode_enum_class(0) != 0) { bad += 1; }
    if (var_on_incomplete(0) != 0) { bad += 1; }
    if (var_on_incomplete(0) != 0) { bad += 1; }
    if (mode_enum_class(1) != 2) { bad += 1; }
    if (mode_enum_class(2) != 2) { bad += 1; }
    if (mode_enum_class(1) != 2) { bad += 1; }
    if (mode_enum_class(1) != 2) { bad += 1; }
    if (mode_enum_class(1) != 2) { bad += 1; }
    var a3: i32 = 0;
    var a4: i32 = 0;
    var a5: i32 = 0;
    var a6: i32 = 0;
    var a7: i32 = 0;
    var a8: i32 = 0;
    var a9: i32 = 0;
    var a10: i32 = 0;
    var a11: i32 = 0;
    var a12: i32 = 0;
    if (var_on_incomplete(1) != 1) { bad += 1; }
    if (var_on_incomplete(2) != 1) { bad += 1; }
    if (var_on_incomplete(1) != 1) { bad += 1; }
    if (var_on_incomplete(2) != 1) { bad += 1; }
    if ((EnumType.E4 as i32) != 0) { bad += 1; }
    if ((CompleteType3.A1b as i32) != 0) { bad += 1; }
    if ((CompleteY2.B4 as i32) != 1) { bad += 1; }
    return bad;
}
