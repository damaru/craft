// source: refs/rust/src/llvm-project/clang/test/Sema/warn-duplicate-enum.c
// tags: sema warn-duplicate-enum
// review: ok
// c-note: upstream is a -verify -Wduplicate-enum matrix: three named enums
// (A, B, C) and D warn about implicitly-assigned duplicate values, E/F/G
// and anonymous H/I/J/K/L/M/N show the no-warning shapes, and enum1/enum2
// both define VALUE (the second is an expected-error redefinition).
// Explicit enum discriminants are dropped by the emitter (implicit order +
// consts) and a negative discriminant makes even `as i32` of an enumerator
// E314, so every enum keeps only its members in C order with implicit
// discriminants and the C values become named consts below (A3=0, B2=0,
// B5=-1, C1=0, D3=2, the rest implicit). Anonymous enums get tag names
// H/I/J/K/L/M/N (SafeC enums are named); their members keep C names.
// enum2 is dropped as the expected-error shape, keeping enum1.VALUE as
// the single well-formed definition. The #ifdef CPP BigEnumerators block
// is dropped (C++ scoped underlying type, no SafeC form). main is added
// asserting implicit values and the named consts (no main upstream).
enum A { A1, A2, A3, A4 }
enum B { B1, B2, B3, B4, B5, B6 }
enum C { C1, C2, C3 }
enum D { D1, D2, D3, D4, D5 }
enum E { E1, E2, E3 }
enum F { F1, F2, FCount, FMax }
enum G { G1, G2, GMax, GCount }
enum H { H1, H2, H3, H4 }
enum I { I1, I2, I3, I4, I5, I6 }
enum J { J1, J2, J3 }
enum K { K1, K2, K3, K4, K5 }
enum L { L1, L2, L3 }
enum M { M1, M2, MCount, MMax }
enum N { N1, N2, NMax, NCount }
enum enum1 { VALUE }

const A1_val: i32 = 0;
const A2_val: i32 = -1;
const A3_val: i32 = 0;
const B1_val: i32 = -1;
const B2_val: i32 = 0;
const B5_val: i32 = -1;
const C1_val: i32 = 0;
const C2_val: i32 = -1;
const D3_val: i32 = 2;
const H1_val: i32 = 0;
const H2_val: i32 = -1;
const H3_val: i32 = 0;
const I1_val: i32 = -1;
const I2_val: i32 = 0;
const I5_val: i32 = -1;
const I6_val: i32 = 0;
const J2_val: i32 = -1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (A.A1 as i32 != 0) { bad += 1; }
    if (A.A3 as i32 != 2) { bad += 1; }
    if (A3_val != 0) { bad += 1; }
    if (B.B5 as i32 != 4) { bad += 1; }
    if (B5_val != -1) { bad += 1; }
    if (C.C3 as i32 != 2) { bad += 1; }
    if (D.D4 as i32 != 3) { bad += 1; }
    if (E.E3 as i32 != 2) { bad += 1; }
    if (F.FMax as i32 != 3) { bad += 1; }
    if (G.GCount as i32 != 3) { bad += 1; }
    if (H.H4 as i32 != 3) { bad += 1; }
    if (I.I6 as i32 != 5) { bad += 1; }
    if (J.J3 as i32 != 2) { bad += 1; }
    if (K.K5 as i32 != 4) { bad += 1; }
    if (L.L3 as i32 != 2) { bad += 1; }
    if (M.MMax as i32 != 3) { bad += 1; }
    if (N.NCount as i32 != 3) { bad += 1; }
    if (enum1.VALUE as i32 != 0) { bad += 1; }
    if (A2_val != -1) { bad += 1; }
    if (B1_val != -1) { bad += 1; }
    if (C2_val != -1) { bad += 1; }
    if (D3_val != 2) { bad += 1; }
    if (H2_val != -1) { bad += 1; }
    if (I1_val != -1) { bad += 1; }
    if (I5_val != -1) { bad += 1; }
    if (J2_val != -1) { bad += 1; }
    return bad;
}
