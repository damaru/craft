// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-attribute-keywords.c
// tags: parser c2x
// review: ok
// c-note: upstream is a 140-line -verify matrix placing the arm SME keywords
// __arm_streaming / __arm_inout("za") (ATTR_USE/ATTR_NAME, substituted by
// sed) in every declarator position on enums, structs, unions, functions,
// parameters, locals and statements, nearly all expected-error ("only
// applies to non-K&R-style functions", "cannot appear here", "misplaced",
// "cannot be applied to a declaration/statement"). SafeC has no arm SME
// keywords and no such attributes, so every keyword is dropped and each
// declaration is kept in well-formed shape, folding the matrix to its
// distinct declaration kinds: enum E (One/Two/Three), anonymous enum
// value Four, enum E2 (Five), anonymous Six, enum E3 (Seven); struct S1
// with plain i32 fields i-m-n and bitfield-shaped o/p/q/r as plain i32
// fields (bit-fields have no SafeC form); struct S2/S3; union U (double
// fields (struct-of-array fields fail with E600-slice, flattened to i32);
// becomes f64 field d plus i32 i) and U2/U3; incomplete-struct/union/enum
// forward decls become structs/unions/enums with a dummy i32 field (empty
// types fail); f1-f11 become plain typed functions with the valid
// placements kept: f4(void) ATTR_USE (after the declarator, the one
// no-diagnostic function form) becomes a plain fn, and fn-pointer locals
// fp1/fp2 in f9/f11 become (i32)->i32 / (i32)->void fn-pointer typed
// locals initialised from stub fns (ptr params do not lower, and null to a
// ptr param does not lower). The malformed-parentheses block
// (invalid_parentheses1-8, expected-errors) is folded to plain i32
// globals keeping the names. Statement placements in f11 (goto foo,
// ATTR_USE on statements/labels/asm) have no SafeC form (goto is E399) and
// are dropped, keeping the function bodies as plain statements. The
// `int (*fp1)(void)ATTR_USE`-style placements and the K&R definitions f6
// and the f7 function-pointer return (array return emits invalid C, and a
// fn returning a fn pointer breaks the emitter) are folded to plain typed
// helpers. sizeof(struct ATTR_USE S5) is dropped (sizeof is E600-slice).
// main is added (C test has none) and exercises the kept shapes.
enum E {
    One,
    Two,
    Three
}

enum E2 {
    Five
}
enum E3 {
    Seven
}

struct S1 {
    i: i32,
    j: i32,
    k: i32,
    l: i32,
    m: i32,
    n: i32,
    o: i32,
    p: i32,
    q: i32,
    r: i32
}

struct S2 {
    a: i32
}

struct S3 {
    a: i32
}

union U {
    d: f64,
    i: i32
}

union U2 {
    d: f64
}

union U3 {
    d: f64
}

struct IncompleteStruct {
    dummy: i32
}

union IncompleteUnion {
    dummy: i32
}

enum IncompleteEnum {
    dummy
}

fn f1() -> void {
}

fn f2() -> void {
}

fn f3() -> void {
}

fn f4() -> void {
}

fn f5(i: i32, j: i32, k: i32) -> void {
}

fn dummy_ret() -> i32 {
    return 0;
}

fn f7() -> i32 {
    return 0;
}

var a_glob: i32 = 0;
var b_glob: i32 = 0;
var c_glob: i32 = 0;
var d_glob: i32 = 0;
var s_glob: i32 = 0;
var invalid_parentheses1: i32 = 0;
var invalid_parentheses2: i32 = 0;
var invalid_parentheses3: i32 = 0;
var invalid_parentheses4: i32 = 0;
var invalid_parentheses5: i32 = 0;
var invalid_parentheses6: i32 = 0;
var invalid_parentheses7: i32 = 0;
var invalid_parentheses8: i32 = 0;

fn f8() -> i32 {
    var i: i32 = 1;
    var j: i32 = 2;
    var k: i32 = 3;
    var l: i32 = 4;
    return i + j + k + l;
}

fn fp_stub(v: i32) -> i32 {
    return v;
}

fn f9() -> i32 {
    var i2: [10]i32 = [0, ..];
    var fp1: (i32) -> i32 = fp_stub;
    var fp2: (i32) -> i32 = fp_stub;
    var ipp_extra: i32 = 0;
    return fp1(1) + fp2(2) + ipp_extra + i2[0];
}

fn f10(j: i32, k: i32) -> i32 {
    return j + k;
}

fn f11() -> i32 {
    var r: i32 = 0;
    if (1 == 1) { r += 1; }
    match (1) {
        1 => { r += 1; }
        default => { r += 2; }
    }
    return r;
}

fn f6(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    var sv: S1 = S1 { i: 1, j: 2, k: 0, l: 0, m: 3, n: 4, o: 5, p: 6, q: 7, r: 8 };
    var s2v: S2 = S2 { a: 1 };
    var s3v: S3 = S3 { a: 2 };
    var uv: U = U { i: 3 };
    if ((E.One as i32) != 0) { bad += 1; }
    if ((E.Two as i32) != 1) { bad += 1; }
    if ((E.Three as i32) != 2) { bad += 1; }
    if ((E2.Five as i32) != 0) { bad += 1; }
    if ((E3.Seven as i32) != 0) { bad += 1; }
    if (sv.i + sv.j + sv.m + sv.n != 10) { bad += 1; }
    if (sv.k + sv.l != 0) { bad += 1; }
    if (s2v.a + s3v.a != 3) { bad += 1; }
    if (uv.i != 3) { bad += 1; }
    if (f8() != 10) { bad += 1; }
    if (f9() != 3) { bad += 1; }
    if (f10(2, 3) != 5) { bad += 1; }
    if (f11() != 2) { bad += 1; }
    if (f6(4, 5) != 9) { bad += 1; }
    if (f7() != 0) { bad += 1; }
    f1();
    f2();
    f3();
    f4();
    f5(0, 0, 0);
    return bad;
} }
