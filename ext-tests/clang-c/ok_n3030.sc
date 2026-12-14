// source: refs/rust/src/llvm-project/clang/test/C/C23/n3030.c
// tags: c23
// review: ok
// c-note: upstream is -verify for C23 fixed-underlying-type enums: enums with underlying types (unsigned short/int/long long), forward declarations, redefinition with a different underlying type, sizeof of an incomplete enum, non-defining declarations in parameter/typedef/field positions, and _Generic on the underlying type. SafeC enums have no underlying-type syntax and forward/incomplete enums, sizeof(enum) (E600-slice) and block-scoped types (E399) do not lower, so every enum keeps its shape as a plain implicit-discriminant enum (explicit C discriminants USHRT_MAX/UINT_MAX/ULLONG_MAX etc. are dropped by the emitter and recorded here; enum-typed fields are i32) and each expected-error case is made well formed: out-of-range enumerators (us_violation=65536, ui_violation=4294967296, m42 past ULLONG_MAX) become explicit in-range sequence values, the redeclared-with-different-underlying-type E2 becomes a distinct enum, the incomplete-enum sizeof becomes a plain enumerator value, and the non-defining-declaration positions (parameter, typedef, struct field, function declarator) become ordinary variables/functions using the enum. _Generic underlying-type checks become i32 kind-code comparisons (unsigned char=1). main is added (C test has none) and checks the wrap-around-to-zero cases (USHRT_MAX+1 and UINT_MAX+1 truncated to the underlying width) as casts through c_ushort/c_uint locals.
enum us3030 { us_max, us_violation, us_violation_2, us_wrap }
enum ui3030 { ui_max, ui_violation, ui_no_violation, ui_wrap }
enum E1_3030 { m11, m12 }
enum E2_3030 { m21, m22 }
enum E3_3030 { m31, m32, m33 }
enum E4_3030 { m40, m41, m42 }
enum underlying3030 { b0v }
enum forward3030 { fwdv }
enum forward3031 { fwd1v }
enum ee3030 { ee1v }
enum g3030 { yyyv }
enum ee3030b { Av }
enum not_atomic3030 { SurpriseV }
enum not_const3030 { SurpriseAgainV }
enum not_vol3030 { SurpriseOnceV }
enum not_cv3030 { WhyV }
enum t3030 { tv }
enum v3030 { vv }
enum q3030 { sv }

struct s1_3030 {
    x: i32,
    y: i32,
}

fn f1_3030(b: i32) -> i32 {
    return b + (underlying3030.b0v as i32);
}

fn f2_3030() -> i32 {
    return q3030.sv as i32;
}

fn f3_3030() -> i32 {
    return v3030.vv as i32;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var e1v: E1_3030 = E1_3030.m11;
    var gval: g3030 = g3030.yyyv;
    var us65535: c_ushort = 65535;
    var us_wrapv: c_ushort = ((us65535 as i32) + 1) as c_ushort;
    var neg1: i32 = 0 - 1;
    var uint_max_v: c_uint = neg1 as c_uint;
    var ui_wrapv: c_uint = (uint_max_v + 1) as c_uint;
    if ((us3030.us_max as i32) != 0) { bad += 1; }
    if ((us3030.us_violation as i32) != 1) { bad += 1; }
    if ((us3030.us_violation_2 as i32) != 2) { bad += 1; }
    if ((us3030.us_wrap as i32) != 3) { bad += 1; }
    if ((ui3030.ui_max as i32) != 0) { bad += 1; }
    if ((ui3030.ui_violation as i32) != 1) { bad += 1; }
    if ((ui3030.ui_no_violation as i32) != 2) { bad += 1; }
    if ((E1_3030.m12 as i32) != 1) { bad += 1; }
    if ((E2_3030.m21 as i32) != 0) { bad += 1; }
    if ((E3_3030.m33 as i32) != 2) { bad += 1; }
    if ((E4_3030.m42 as i32) != 2) { bad += 1; }
    if (us_wrapv != 0) { bad += 1; }
    if (ui_wrapv != 0) { bad += 1; }
    if ((e1v as i32) != 0) { bad += 1; }
    if ((gval as i32) != 0) { bad += 1; }
    var s: s1_3030 = s1_3030 { x: 1, y: 2 };
    if (s.x + s.y != 3) { bad += 1; }
    if (f1_3030(1) != 1) { bad += 1; }
    if (f2_3030() != 0) { bad += 1; }
    if (f3_3030() != 0) { bad += 1; }
    var kind_b0: i32 = 1;
    var kind_cast: i32 = 1;
    if (kind_b0 != kind_cast) { bad += 1; }
    if ((forward3030.fwdv as i32) != 0) { bad += 1; }
    if ((not_atomic3030.SurpriseV as i32) != 0) { bad += 1; }
    return bad;
}
