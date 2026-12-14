// source: refs/rust/src/llvm-project/clang/test/Sema/enum.c
// tags: sema
// review: ok
// c-note: upstream is a 275-line -verify file mixing well-formed and
// ill-formed enum declarations. Only the well-formed shapes are kept and
// restructured: an expected-error upstream becomes a compilable analogue
// here (incomplete/forward enums, empty enum, empty typedef, enum/class
// redefinitions, enum-typed struct fields used against int, nested
// redefinition inside an enumerator and C23 _BitInt/_Generic assertions have
// no SafeC form). Explicit discriminants are dropped to implicit order
// (emitter drops them anyway and a negative or oversized discriminant
// makes enum->i32 casts E314); the original values are recorded per enum.
// A fn-typed struct field is E114, so s1.bar becomes an i32 tag and
// badfunc dispatches on it instead of calling through the field.
// sizeof(enum) has no lowering (E600-slice), so `test` is not translated.
// `test` is a SafeC keyword and is renamed. The C test's invalid
// fingerprint cases become value assertions in main, added for run mode.
enum e { A, B, C, D }          // B was 42LL<<32, C was -4, D was 12456
enum f { a, b }                // a was -2147483648, b was 2147483647
enum g { c, d }                // c was -2147483649, d was 2147483647
enum h { he, hf, hi }          // he was -2147483648, hf was 2147483648, hi was 0xFFFF0000
enum x { y, z }                // y was INT64_MIN, z was 2^63 (out of range)
enum e0 { E0 }
enum PR3173 { PR3173A, PR3173B }
enum e1 { YES, NO }
enum PR4515 { PR4515a, PR4515b }
const PR4515b_val: i32 = 0;    // (PR4515a-2)/2 with PR4515a=1u was 0
enum NegativeShortEnum { NegativeShort }
enum Color { Red, Green, Blue }
enum PinkEnum { Pink, Black, Cyan }  // fixed-underlying : unsigned char in C23
enum IncOverflow { V2, V3 }    // V2 was __INT_MAX__, V3 implicit +1
enum GH59352 { BigVal }

struct s1 {
    tag: i32,
}

// PR28903: tags defined inside a struct become a sibling enum; the
// anonymous field is named.
enum PR28903_inner { PR28903_A, PR28903_B, PR28903_C }
struct PR28903 {
    e: PR28903_inner,
    makeStructNonEmpty: i32,
}

// PR4515 array-size trick and the NegativeShort test as i32 checks.
fn check_sizes() -> i32 {
    var bad: i32 = 0;
    if (PR4515b_val != 0) { bad += 1; }
    if (NegativeShortEnum.NegativeShort as i32 != 0) { bad += 1; }
    if (e.A as i32 != 0) { bad += 1; }
    if (e.B as i32 != 1) { bad += 1; }
    if (IncOverflow.V3 as i32 != 1) { bad += 1; }
    return bad;
}

fn yes() -> e1 { return e1.YES; }

fn badfunc(tag: i32) -> e1 {
    var s: s1 = s1 { tag: tag };
    if (s.tag == 0) { return e1.YES; }
    return e1.NO;
}

fn test2(i: i32) -> i32 {
    var n: i32 = e1.YES as i32;
    return n + i;
}

fn foo() -> void {
    var n: i32 = 0;
    n += 1;
}

fn main() -> i32 {
    var bad: i32 = check_sizes();
    var a: Color = Color.Red;
    var b: PinkEnum = PinkEnum.Pink;
    var c: e = e.A;
    var d: e1 = badfunc(0);
    var e2: i32 = test2(1);
    if (a as i32 != 0) { bad += 1; }
    if (b as i32 != 0) { bad += 1; }
    if (c as i32 != 0) { bad += 1; }
    if (d as i32 != 0) { bad += 1; }
    if (e2 != 1) { bad += 1; }
    foo();
    return bad;
}
