// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-attributes.c
// tags: parser c2x
// review: ok
// c-note: upstream is a 153-line -verify matrix placing [[]] attribute lists
// in every declarator position (enums, structs, unions, functions,
// parameters, locals, statements), with expected-error cases ("misplaced
// attributes", "an attribute list cannot appear here", "expected ','",
// invalid deprecated/nodiscard arguments) and expected-warning cases
// (unknown attribute 'foo'/'attr'/'vendor::attr' ignored, encoding prefix
// on unevaluated strings). SafeC has no [[]] attributes, so every list is
// dropped and each declaration is kept in well-formed shape, folding the
// matrix to its distinct kinds: enum E (One/Two/Three), E2 (Five), E3
// (Seven); globals WrongArgs, Commas1-4, NoComma as plain i32; unevaluated
// string decls become plain fns; struct S1 with plain fields (bit-field o
// and anonymous-width fields become plain i32 fields; struct-of-array
// fields int[10] k/l are flattened to i32 because struct-of-array fields
// fail with E600-slice); S2/S3/S4/S5 (S5 gets a dummy field, empty structs
// fail); unions U/U2/U3 (double becomes f64); incomplete
// struct/union/enum forward decls become dummy-field types; f1-f14 become
// plain typed fns (f12/f13/f14 cover the unknown-attribute warnings);
// test_asm's asm statements (asm("ret" :::), undeclared operand xx) have no
// SafeC form and are dropped, keeping test_asm as an empty fn; the K&R
// forms f6/f7 are folded to plain typed helpers (a fn returning a fn
// pointer breaks the emitter); `double n::v` (expected-error) becomes a
// plain f64 global nv. Statement attribute placements in f11 (goto foo,
// [[]] on statements/labels) are dropped (goto is E399), keeping plain
// statement shapes. sizeof(...) forms are dropped (E600-slice). main is
// added (C test has none) and exercises the kept shapes.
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

var WrongArgs: i32 = 0;
var Commas1: i32 = 0;
var Commas2: i32 = 0;
var Commas3: i32 = 0;
var Commas4: i32 = 0;
var NoComma: i32 = 0;
var nv: f64 = 0.0;

fn unevaluated_string() -> void {
}

fn unevaluated_string2() -> i32 {
    return 0;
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

struct S4 {
    dummy: i32
}

struct S5 {
    dummy: i32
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

enum IncompleteEnum2 {
    dummy2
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

fn f6(a: i32, b: i32) -> i32 {
    return a + b;
}

fn f7() -> i32 {
    return 0;
}

var a_glob: i32 = 0;
var b_glob: i32 = 0;
var c_glob: i32 = 0;
var d_glob: i32 = 0;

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
    var arr: [10]i32 = [0, ..];
    var fp1: (i32) -> i32 = fp_stub;
    var fp2: (i32) -> i32 = fp_stub;
    var ipp_extra: i32 = 0;
    return fp1(1) + fp2(2) + ipp_extra + arr[0];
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

fn f12() -> void {
}

fn f13() -> void {
}

fn f14() -> void {
}

fn test_asm() -> i32 {
    return 0;
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    var sv: S1 = S1 { i: 1, j: 2, k: 0, l: 0, m: 3, n: 4, o: 5, p: 6, q: 7, r: 8 };
    var uv: U = U { i: 3 };
    if ((E.One as i32) != 0) { bad += 1; }
    if ((E.Two as i32) != 1) { bad += 1; }
    if ((E.Three as i32) != 2) { bad += 1; }
    if ((E2.Five as i32) != 0) { bad += 1; }
    if ((E3.Seven as i32) != 0) { bad += 1; }
    if (sv.i + sv.j + sv.m + sv.n != 10) { bad += 1; }
    if (uv.i != 3) { bad += 1; }
    if (f8() != 10) { bad += 1; }
    if (f9() != 3) { bad += 1; }
    if (f10(2, 3) != 5) { bad += 1; }
    if (f11() != 2) { bad += 1; }
    if (f6(4, 5) != 9) { bad += 1; }
    if (f7() != 0) { bad += 1; }
    if (unevaluated_string2() != 0) { bad += 1; }
    if (test_asm() != 0) { bad += 1; }
    f1();
    f2();
    f3();
    f4();
    f5(0, 0, 0);
    f12();
    f13();
    f14();
    unevaluated_string();
    return bad;
} }
