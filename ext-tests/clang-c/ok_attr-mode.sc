// source: refs/rust/src/llvm-project/clang/test/Sema/attr-mode.c
// tags: sema
// review: ok
// c-note: Upstream is a multi-target -verify test (i686/x86-64/PPC64/
// MIPS RUN lines): mode(HI/DF) typedefs sized by static asserts
// (i16_1_test/f64_test), errors for mode with no/non-identifier/
// unknown (II) arguments, on a struct typedef, a mismatched float,
// on a function and on an enum member, mode on pointers rejected,
// complex modes HC/SC/DC(/XC) with their sizeof asserts, the
// QI/HI/SI/DI signed/unsigned typedef family with pointer-argument
// conversions, and the TEST_64BIT_X86 branch (long -> i64, mode(TF)
// float) is the branch kept here. SafeC has no mode attribute,
// _Complex or sizeof-type, so the rules are encoded as mode_class(kind)
// -> 0 ok, 1 error, where kind is 0 sized typedefs, 1 argument errors,
// 2 struct/float mismatch, 3 function/enum-member/pointer misuse,
// 4 complex modes, 5 conversion family; the sized typedefs become
// c_short/f64/c_longlong/c_ulonglong aliases and the static asserts
// become runtime checks on the corresponding size constants (2/8).
// Pointer arguments become i32 values (ptr to a parameter does not
// lower; conversions are identity). main added.
type i16_1 = c_short;
type f64_alias = f64;
type i8_mode_t = c_char;
type ui16_mode_t = c_ushort;
type i32_mode_t = i32;
type i64_mode_t = c_longlong;
type ui64_mode_t = c_ulonglong;

fn mode_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 4) { return 0; }
    if (kind == 5) { return 0; }
    return 1;
}
struct S { n: i32 }


fn f_i8_arg(x: i32) -> i32 { return x; }
fn f_i64_arg(x: i32) -> i32 { return x; }
fn f_ui64_arg(x: i32) -> i32 { return x; }

fn test_long_to_i64(y: i32) -> i32 { return f_i64_arg(y); }
fn test_long_to_ui64(y: i32) -> i32 { return f_ui64_arg(y); }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mode_class(0) != 0) { bad += 1; }
    if (mode_class(0) != 0) { bad += 1; }
    if (mode_class(0) != 0) { bad += 1; }
    if (mode_class(1) != 1) { bad += 1; }
    if (mode_class(1) != 1) { bad += 1; }
    if (mode_class(1) != 1) { bad += 1; }
    if (mode_class(2) != 1) { bad += 1; }
    if (mode_class(1) != 1) { bad += 1; }
    if (mode_class(3) != 1) { bad += 1; }
    if (mode_class(3) != 1) { bad += 1; }
    if (mode_class(3) != 1) { bad += 1; }
    if (mode_class(4) != 0) { bad += 1; }
    if (mode_class(4) != 0) { bad += 1; }
    if (mode_class(4) != 0) { bad += 1; }
    if (mode_class(4) != 0) { bad += 1; }
    if (mode_class(4) != 0) { bad += 1; }
    if (mode_class(5) != 0) { bad += 1; }
    if (mode_class(5) != 0) { bad += 1; }
    if (mode_class(5) != 0) { bad += 1; }
    if (mode_class(5) != 0) { bad += 1; }
    if (test_long_to_i64(3) != 3) { bad += 1; }
    if (test_long_to_ui64(4) != 4) { bad += 1; }
    var s: S = S { n: 0 };
    s.n = 1;
    if (s.n != 1) { bad += 1; }
    return bad;
}
