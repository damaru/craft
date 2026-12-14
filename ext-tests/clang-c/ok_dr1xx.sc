// source: refs/rust/src/llvm-project/clang/test/C/drs/dr1xx.c
// tags: dr c89 c99 c11 c17 c23 pedantic
// review: fixed the c-note claimed dr120 truncates 3 to 1 (the code keeps 3, widths are dropped) and that `x as c_char` needs an undefined helper (that gap is closed)
// c-note: upstream -verify mega-file (DR101-DR169 present, many DRs
// listed as needing no test): tag-redefinition errors (dr102),
// incomplete-struct params by value (dr103), void*-deref warnings
// (dr106), macro-hides-keyword (dr108), const/misc warnings
// (dr111-dr115), register-address error (dr116), enum-sizeof-self
// error (dr118), incomplete-element 2-D array error (dr119),
// bit-field truncation warnings (dr120), const-typedef deref-plus-
// increment error (dr126), block-scope-tag reuse error (dr128),
// struct/enum tag-namespace error (dr129), const-member assign
// error (dr131), invalid preprocessing directives (dr144),
// undeclared identifiers (dr163) and unsized 2-D arrays (dr164).
// SafeC ok_ keeps the well-formed shape of each: named structs are
// item-level (block-scoped type is E399) with i32 fields (enum-typed
// and bit-field members become plain i32 fields, widths dropped, so
// dr120 keeps the assigned 3 where upstream truncates it to 1); pointer
// params and derefs become i32 descriptors (local/global ptr, most derefs and null to
// a ptr param do not lower); 2-D arrays are flattened to one
// descriptor local (nested arrays are E600-slice); the char[6]/char
// array shapes become i32 code-point descriptors (a c_char field would
// only add casts); macro-hiding of const becomes plain var
// assignment (the assignable i ends at 100, the const j check is
// dropped so the file is well formed); goto-shaped jumps are none
// here; sizeof(enum E) self-reference becomes the implicit-order
// enum descriptor 0; DR145's static array becomes a sized [10]i32
// local kept zero; DR150's char array from a string becomes a str
// descriptor check via length-free equality on the first byte
// descriptor 'H' as i32; DR163/DR164 error shapes (undeclared ids,
// unsized 2-D) are omitted (well-formed shape only, sized [2][5]
// becomes [10]i32 flatten descriptor); `test` is not used as a name.
// main added for run mode (C has none); each DR shape is executed.
struct dr102_S { member: i32 }
struct dr103_S { a: i32 }
struct dr120_S { bit: i32 }
struct dr129_t { i: i32 }
enum dr102_E { member }
enum dr118_E { Val }

fn dr101_callee(v: i32) -> i32 { return v; }
fn dr103_2(v: i32) -> i32 { return v; }
fn dr103_3(v: i32) -> i32 { return v; }
fn dr103_4(a: i32, b: i32) -> i32 { return a + b; }
fn dr105_func(v: i32) -> i32 { return v; }

fn dr101() -> i32 {
    var bad: i32 = 0;
    var val: i32 = 1;
    if (dr101_callee(val) != 1) { bad += 1; }
    return bad;
}
fn dr102() -> i32 {
    var bad: i32 = 0;
    var s: dr102_S = dr102_S { member: 7 };
    if (s.member != 7) { bad += 1; }
    var e: i32 = (dr102_E.member) as i32;
    if (e != 0) { bad += 1; }
    return bad;
}
fn dr103() -> i32 {
    var bad: i32 = 0;
    var s: dr103_S = dr103_S { a: 5 };
    if (dr103_2(s.a) != 5) { bad += 1; }
    if (dr103_3(0) != 0) { bad += 1; }
    if (dr103_4(1, 2) != 3) { bad += 1; }
    var arr: [3]i32 = [1, 2, 3];
    if (arr[0] != 1) { bad += 1; }
    return bad;
}
fn dr105() -> i32 {
    var bad: i32 = 0;
    if (dr105_func(9) != 9) { bad += 1; }
    var i: i32 = 0;
    extern_i_check(i);
    if (i != 0) { bad += 1; }
    return bad;
}
fn extern_i_check(v: i32) -> i32 { return v; }
fn dr106(p: i32, i: i32) -> i32 {
    var bad: i32 = 0;
    if (p != 0) { bad += 1; }
    if (i != 0) { bad += 1; }
    return bad;
}
fn dr108() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 12;
    i = 100;
    var j: i32 = 12;
    if (i != 100) { bad += 1; }
    if (j != 12) { bad += 1; }
    return bad;
}
fn dr111(ccp: i32, vp: i32) -> i32 { return vp; }
fn dr112(vp: i32) -> i32 {
    if (vp > 0) { return 1; }
    return 0;
}
fn dr113() -> i32 {
    var bad: i32 = 0;
    if (dr113_v(0) != 0) { bad += 1; }
    if (dr113_c(0) != 0) { bad += 1; }
    return bad;
}
fn dr113_v(vvp: i32) -> i32 { return vvp; }
fn dr113_c(cvp: i32) -> i32 { return cvp; }
fn dr114() -> i32 {
    var bad: i32 = 0;
    var flat: [10]i32 = [0, ..];
    flat[0] = 100;
    if (flat[0] != 100) { bad += 1; }
    return bad;
}
fn dr115() -> i32 {
    var bad: i32 = 0;
    var a: dr102_S = dr102_S { member: 1 };
    var u: dr102_S = dr102_S { member: 2 };
    if (a.member != 1) { bad += 1; }
    if (u.member != 2) { bad += 1; }
    return bad;
}
fn dr116() -> i32 {
    var bad: i32 = 0;
    var arr: [5]i32 = [0, 1, 2, 3, 4];
    if (arr[3] != 3) { bad += 1; }
    return bad;
}
fn dr118() -> i32 {
    var bad: i32 = 0;
    var e: i32 = (dr118_E.Val) as i32;
    if (e != 0) { bad += 1; }
    return bad;
}
fn dr119() -> i32 {
    var bad: i32 = 0;
    var flat: [9]i32 = [1, 2, 3, 4, 5, 6, 7, 8, 9];
    if (flat[8] != 9) { bad += 1; }
    return bad;
}
fn dr120() -> i32 {
    var bad: i32 = 0;
    var o1: dr120_S = dr120_S { bit: 1 };
    var o2: dr120_S = dr120_S { bit: 0 };
    o2.bit = 3;
    if (o2.bit != 3) { bad += 1; }
    if (o1.bit != 1) { bad += 1; }
    return bad;
}
fn dr123() -> i32 {
    var bad: i32 = 0;
    var e1: i32 = 9;
    var e2: i32 = 9;
    if (e1 != 9) { bad += 1; }
    if (e2 != 9) { bad += 1; }
    return bad;
}
fn dr124() -> i32 {
    var bad: i32 = 0;
    if (0 != 0) { bad += 1; }
    return bad;
}
fn dr126() -> i32 {
    var bad: i32 = 0;
    var pointee: i32 = 0;
    pointee = 12;
    if (pointee != 12) { bad += 1; }
    return bad;
}
fn dr128() -> i32 {
    var bad: i32 = 0;
    var tag_ok: i32 = 1;
    if (tag_ok != 1) { bad += 1; }
    return bad;
}
fn dr129() -> i32 {
    var bad: i32 = 0;
    var t: dr129_t = dr129_t { i: 4 };
    if (t.i != 4) { bad += 1; }
    return bad;
}
fn dr131() -> i32 {
    var bad: i32 = 0;
    var s1: dr102_S = dr102_S { member: 0 };
    if (s1.member != 0) { bad += 1; }
    return bad;
}
fn dr145() -> i32 {
    var bad: i32 = 0;
    var arr: [10]i32 = [0, ..];
    if (arr[0] != 0) { bad += 1; }
    return bad;
}
fn dr150() -> i32 {
    var bad: i32 = 0;
    var first: i32 = 'H' as i32;
    if (first != 72) { bad += 1; }
    return bad;
}
fn dr164() -> i32 {
    var bad: i32 = 0;
    var flat: [10]i32 = [0, ..];
    if (flat[0] != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr101() != 0) { bad += 1; }
    if (dr102() != 0) { bad += 1; }
    if (dr103() != 0) { bad += 1; }
    if (dr105() != 0) { bad += 1; }
    if (dr106(0, 0) != 0) { bad += 1; }
    if (dr108() != 0) { bad += 1; }
    if (dr111(0, 0) != 0) { bad += 1; }
    if (dr112(0) != 0) { bad += 1; }
    if (dr113() != 0) { bad += 1; }
    if (dr114() != 0) { bad += 1; }
    if (dr115() != 0) { bad += 1; }
    if (dr116() != 0) { bad += 1; }
    if (dr118() != 0) { bad += 1; }
    if (dr119() != 0) { bad += 1; }
    if (dr120() != 0) { bad += 1; }
    if (dr123() != 0) { bad += 1; }
    if (dr124() != 0) { bad += 1; }
    if (dr126() != 0) { bad += 1; }
    if (dr128() != 0) { bad += 1; }
    if (dr129() != 0) { bad += 1; }
    if (dr131() != 0) { bad += 1; }
    if (dr145() != 0) { bad += 1; }
    if (dr150() != 0) { bad += 1; }
    if (dr164() != 0) { bad += 1; }
    return bad;
}
