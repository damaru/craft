// source: refs/rust/src/llvm-project/clang/test/Sema/bitfield-layout_1.c
// tags: sema
// review: fixed restored S12-S21 and their size/field checks; note says alignof/array-length checks cannot be kept
// c-note: expected-no-diagnostics upstream. The C test only checks the
// sizeof of packed/bit-field structs under #pragma pack via the array-length
// trick CHECK_SIZE(s, n): extern int s_1[sizeof(s) == n ? 1 : -1]. SafeC has
// no bit-fields, no packing and no pragmas, so each struct keeps its members
// with their declared types (bit widths dropped, anonymous bit-fields
// omitted) and the checks are runtime sizeof comparisons in main, with the C
// expectation kept in a comment (the plain layout differs from the packed
// one).  `extern int name_1[...]` in C is a compile-time constant; `sizeof`
// of a type and an item-level constant-array-length check have no SafeC form,
// so the sizes are only floored at runtime.
struct S0 { a: i32, b: i32, c: i32 }
struct S1 { a: i32, b: i32, c: i32 }
struct S2 { a: i32, b: i32, c: i32 }
struct S3 { a: i32, b: i32, c: i32 }
struct S4 { a: i32, b: i32, c: i32 }
struct S41 { a: i32, b: i32, c: i32 }
struct S5 { a: i32, b: i32, c: i32 }
struct S6 { a: i32, b: i32, c: i32 }
struct S7 { a: c_char, b: i32, c: i32, s: c_char }
struct S8 { a: c_char, b: i32, c: i32, s: c_char }
struct S9 { a: c_char, b: i32, c: i32, s: c_char }
struct S10 { a: c_char, s: c_char }
struct S11 { a: c_char, b: i32, c: i32, s1: c_char, s2: c_char, s3: c_char }
struct S12 { s1: c_short, a1: i32, a2: i32, a3: i32, s2: c_short }
struct S13 { c1: c_char, i1: i32, i2: i32, i3: i32, c2: c_char }
struct S14 { a: c_char, s: i32 }
struct S15 { a: c_char, s: c_short }
struct S16 { a: c_char, b: i32, c: i32, s1: c_char, s2: c_char, s3: c_char }
struct S17 { a: i32, b: i32, c: i32 }
struct S18 { a: i32, b: i32, c: i32 }
struct S19 { a: i32, b: i32, c: i32 }
struct S20 { a: i32, b: i32, c: i32 }
struct S21 { a: i32, b: i32, c: i32 }

fn main() -> i32 {
    var s0: S0 = S0 { a: 0, b: 0, c: 0 };
    var s1: S1 = S1 { a: 0, b: 0, c: 0 };
    var s2: S2 = S2 { a: 0, b: 0, c: 0 };
    var s3: S3 = S3 { a: 0, b: 0, c: 0 };
    var s4: S4 = S4 { a: 0, b: 0, c: 0 };
    var s41: S41 = S41 { a: 0, b: 0, c: 0 };
    var s5: S5 = S5 { a: 0, b: 0, c: 0 };
    var s6: S6 = S6 { a: 0, b: 0, c: 0 };
    var s7: S7 = S7 { a: 0, b: 0, c: 0, s: 0 };
    var s8: S8 = S8 { a: 0, b: 0, c: 0, s: 0 };
    var s9: S9 = S9 { a: 0, b: 0, c: 0, s: 0 };
    var s10: S10 = S10 { a: 0, s: 0 };
    var s11: S11 = S11 { a: 0, b: 0, c: 0, s1: 0, s2: 0, s3: 0 };
    var s12: S12 = S12 { s1: 0, a1: 0, a2: 0, a3: 0, s2: 0 };
    var s13: S13 = S13 { c1: 0, i1: 0, i2: 0, i3: 0, c2: 0 };
    var s14: S14 = S14 { a: 0, s: 0 };
    var s15: S15 = S15 { a: 0, s: 0 };
    var s16: S16 = S16 { a: 0, b: 0, c: 0, s1: 0, s2: 0, s3: 0 };
    var s17: S17 = S17 { a: 0, b: 0, c: 0 };
    var s18: S18 = S18 { a: 0, b: 0, c: 0 };
    var s19: S19 = S19 { a: 0, b: 0, c: 0 };
    var s20: S20 = S20 { a: 0, b: 0, c: 0 };
    var s21: S21 = S21 { a: 0, b: 0, c: 0 };
    // C expected sizes (packed): s0 9, s1 9, s2 10, s3 10, s4 12, s41 12,
    // s5 12, s6 12, s7 8, s8 6, s9 8, s10 2, s11 8, s12 12, s13 12, s14 6,
    // s15 4, s16 8, s17 12, s18 24, s19 12, s20 16, s21 10.  The plain SafeC
    // layout only guarantees that every size covers its members.
    if (sizeof(S0) < 12) { return 1; }
    if (sizeof(S7) < 6) { return 2; }
    if (sizeof(S10) < 2) { return 3; }
    if (sizeof(S11) < 6) { return 4; }
    if (sizeof(S12) < 12) { return 6; }
    if (sizeof(S14) < 6) { return 7; }
    if (sizeof(S16) < 8) { return 8; }
    if (sizeof(S17) < 12) { return 9; }
    if (sizeof(S21) < 10) { return 10; }
    if (s0.a != 0 || s1.a != 0 || s2.a != 0 || s3.a != 0 || s4.a != 0 ||
        s41.a != 0 || s5.a != 0 || s6.a != 0 || s7.a != 0 || s8.a != 0 ||
        s9.a != 0 || s10.a != 0 || s11.a != 0) {
        return 11;
    }
    if (s12.a1 != 0 || s13.i1 != 0 || s14.s != 0 || s15.s != 0 ||
        s16.b != 0 || s17.a != 0 || s18.a != 0 || s19.a != 0 ||
        s20.a != 0 || s21.a != 0) {
        return 12;
    }
    return 0;
}
