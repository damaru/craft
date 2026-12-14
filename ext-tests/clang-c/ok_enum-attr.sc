// source: refs/rust/src/llvm-project/clang/test/Sema/enum-attr.c
// tags: sema
// review: ok
// c-note: upstream is a -verify warning matrix for the enum_extensibility
// (closed/open) and flag_enum attributes over six enums (Enum, EnumClosed,
// EnumOpen, EnumFlag, EnumFlagClosed, EnumFlagOpen) plus invalid-argument
// and on-struct error forms. SafeC has no such attributes, and explicit enum
// discriminants are dropped by the emitter (implicit order + consts), so:
// each enum keeps its name with implicit discriminants (A0/A1 = 0/1 etc.),
// the C discriminant values (1, 10, 8) become named consts, enum-typed
// locals become plain i32 (enum locals assigned from integers -- assigning
// 100/1/9 to an enum local is not the well-formed shape; the ok_ cases use
// i32 vars holding the C values and match on them), switch becomes match on
// the i32 var with the in-range labels kept as integer patterns (the
// out-of-range case 16 and the redundant-default warnings are dropped), and
// the invalid-attribute enums (arg1, too many/few args, on struct) are
// dropped as expected-error shapes. The open-vs-closed distinction has no
// SafeC counterpart; both are plain enums. Added main returning 0 aggregated
// from test() (upstream is -fsyntax-only, no main).
enum Enum { A0, A1 }
enum EnumClosed { B0, B1 }
enum EnumOpen { C0, C1 }
enum EnumFlag { D0, D1 }
enum EnumFlagClosed { E0, E1 }
enum EnumFlagOpen { F0, F1 }

const CA1: i32 = 10;
const CB1: i32 = 10;
const CC1: i32 = 10;
const CD1: i32 = 8;
const CE1: i32 = 8;
const CF1: i32 = 8;

fn test_fn() -> i32 {
    var bad: i32 = 0;
    var t0: i32 = 1;
    t0 = 1;
    match (t0) {
        1 => { }
        10 => { }
        default => { }
    }
    var t1: i32 = 1;
    t1 = 1;
    match (t1) {
        1 => { }
        10 => { }
        default => { }
    }
    var t2: i32 = 1;
    t2 = 1;
    match (t2) {
        1 => { }
        10 => { }
        default => { }
    }
    var t3: i32 = 1;
    t3 = 9;
    match (t3) {
        1 => { }
        8 => { }
        9 => { }
        default => { }
    }
    var t4: i32 = 1;
    t4 = 9;
    match (t4) {
        1 => { }
        8 => { }
        9 => { }
        default => { }
    }
    var t5: i32 = 1;
    t5 = 9;
    match (t5) {
        1 => { }
        8 => { }
        9 => { }
        default => { }
    }
    if (t0 != 1) { bad += 1; }
    if (t3 != 9) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_fn();
    if (CA1 != 10) { bad += 1; }
    if (CB1 != 10) { bad += 1; }
    if (CC1 != 10) { bad += 1; }
    if (CD1 != 8) { bad += 1; }
    if (CE1 != 8) { bad += 1; }
    if (CF1 != 8) { bad += 1; }
    return bad;
}
