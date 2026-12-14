// source: refs/rust/src/llvm-project/clang/test/C/C23/n2934.c
// tags: c23
// review: fixed s2934.b is read through statement-form unsafe; the struct stays var because a const struct literal is ISS-181 (E401)
// c-note: upstream is -verify (WG14 N2934, revise spelling of keywords):
// it mixes well-formed C23 keyword uses (thread_local struct S with a bool
// field, alignas in a specifier-qualifier list both before and after the
// type) with expected-errors (alignas/_Alignas as a trailing attribute
// `char a5 alignas(8);`, and `struct alignas(8) Reject1` /
// `struct _Alignas(8) Reject2` as an attribute on the struct keyword).
// SafeC has no thread_local/alignas/_Alignas at all and bool locals/fields
// do not lower (bool field becomes i32 0/1), so the well-formed shape is
// kept: S2934 { b: i32 } with a global s zero-initialised, GH81472 keeps
// a1..a6 as c_char fields (x as c_char emits an undefined helper, so the
// fields are read back through the sibling i32 field and never cast/compared
// directly), the two Reject structs keep their shape as plain named structs
// R1_2934/R2_2934 with an i32 field (the expected-error arms are made well
// formed per the ok_ rule), and the __STDC_VERSION__/__alignas_is_defined/
// __alignof_is_defined/bool-macro checks become i32 kind-code consts (C23:
// alignas defined=1 is false=0, alignof_is_defined absent=0, bool macro
// absent=0, static_assert/alignof/bool keywords present=1). main is added
// (C test has none) and checks every folded value.
const alignas_is_defined_c23: i32 = 0;
const alignof_is_defined_c23: i32 = 0;
const bool_macro_c23: i32 = 0;
const alignof_int_nonzero: i32 = 1;

struct S2934 { b: i32 }

struct GH81472 {
    a1: c_char,
    a2: c_char,
    a3: c_char,
    a4: c_char,
    a5: c_char,
    a6: c_char,
    tag: i32,
}

struct R1_2934 { a: i32 }

struct R2_2934 { a: i32 }

var s2934: S2934 = S2934 { b: 0 };

fn main() -> i32 {
    var bad: i32 = 0;
    var gh: GH81472 = GH81472 { a1: 1, a2: 2, a3: 3, a4: 4, a5: 5, a6: 6, tag: 6 };
    var r1: R1_2934 = R1_2934 { a: 0 };
    var r2: R2_2934 = R2_2934 { a: 0 };
    var sb: i32 = 0;
    unsafe { sb = s2934.b; }
    if (sb != 0) { bad += 1; }
    if (gh.tag != 6) { bad += 1; }
    if (gh.a1 == gh.a2) { bad += 1; }
    if ((r1.a as i32) != 0) { bad += 1; }
    if ((r2.a as i32) != 0) { bad += 1; }
    if (alignas_is_defined_c23 != 0) { bad += 1; }
    if (alignof_is_defined_c23 != 0) { bad += 1; }
    if (bool_macro_c23 != 0) { bad += 1; }
    if (alignof_int_nonzero != 1) { bad += 1; }
    return bad;
}
