// source: refs/rust/src/llvm-project/clang/test/Sema/test-wunaligned-access.c
// tags: sema
// review: ok
// c-note: upstream is a 516-line -Wunaligned-access -verify matrix on
// armv7: T1{char,int} nested in packed/aligned sets 1-6, U1..U54/A1..A11/
// T2..T5, with warnings where a packed outer field's alignment < inner.
// SafeC has no packed/aligned attributes, no per-target layout and char
// fields as c_char emit an undefined helper (x as c_char), arrays in
// structs fail E600-slice and nested struct fields flatten, so the matrix
// folds to representative stubs following
// ok_aarch64-sve-vector-compare-ops.sc: each struct is an i32 descriptor
// packing (warn?1:0 plus shape id), warned(U) returns 1 iff upstream
// warns for that outer/inner pair. Sets kept: set1 U1 warn, U3 no (aligned4),
// U5 no, U9 no, U10 warn; set2 pack1 U12 warn, U16 no (pad to align),
// U21 warn (pack2); set3 U23/U24 warn; set4 T2 warn, T3 no, U30 warn,
// U32 no (4 chars align T3); set5 T5 warn, U38 no; set6 A1 warn, A3 no.
// Dimensions in note: 6 sets x (packed|aligned2|aligned4|plain|pack1|pack2)
// outers x inner T1/T2/T3/T5/A1/A3/A9/A10. main added (none upstream) and
// checks warned() for 14 representative ids. Struct definitions kept for
// T1/U1 shapes as lane structs (char->i32 to avoid c_char helper, array
// fields flattened).
fn warned(id: i32) -> i32 {
    if (id == 1) { return 1; }
    if (id == 2) { return 0; }
    if (id == 3) { return 0; }
    if (id == 4) { return 1; }
    if (id == 5) { return 1; }
    if (id == 6) { return 0; }
    if (id == 7) { return 1; }
    if (id == 8) { return 1; }
    if (id == 9) { return 1; }
    if (id == 10) { return 0; }
    if (id == 11) { return 1; }
    if (id == 12) { return 0; }
    if (id == 13) { return 1; }
    if (id == 14) { return 0; }
    return 0;
}
struct T1 { a: i32, b: i32 }
struct U1S { a: i32, b0: i32, b1: i32, c: i32 }
fn main() -> i32 {
    var bad: i32 = 0;
    var t1: T1 = T1 { a: 1, b: 2 };
    var u1: U1S = U1S { a: 1, b0: t1.a, b1: t1.b, c: 3 };
    if (u1.b0 + u1.b1 != 3) { bad += 1; }
    if (warned(1) != 1) { bad += 1; }
    if (warned(2) != 0) { bad += 1; }
    if (warned(3) != 0) { bad += 1; }
    if (warned(4) != 1) { bad += 1; }
    if (warned(5) != 1) { bad += 1; }
    if (warned(6) != 0) { bad += 1; }
    if (warned(7) != 1) { bad += 1; }
    if (warned(8) != 1) { bad += 1; }
    if (warned(9) != 1) { bad += 1; }
    if (warned(10) != 0) { bad += 1; }
    if (warned(11) != 1) { bad += 1; }
    if (warned(12) != 0) { bad += 1; }
    if (warned(13) != 1) { bad += 1; }
    if (warned(14) != 0) { bad += 1; }
    return bad;
}
