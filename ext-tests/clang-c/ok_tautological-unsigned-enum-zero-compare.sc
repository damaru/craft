// source: refs/rust/src/llvm-project/clang/test/Sema/tautological-unsigned-enum-zero-compare.c
// tags: sema
// review: fixed a stale c-note naming a helper `cmp_(x_i64, zero_is_unsigned, op, dir)` that the file does not have (the helpers are `cmp_u`/`cmp_s`)
// c-note: upstream -verify=unsigned,unsigned-signed (Linux unsigned-enum
// default) and -verify=unsigned-signed only (Windows signed default):
// main compares enum A {A_a=0} a and enum B {B_a=-1} b against 0 and 0U
// in all six orders; the unsigned-enum warnings (<0 always false,
// 0<=a always true, 0>a always false, a>=0 always true) fire for a vs 0
// only on unsigned-enum targets, and for a and b vs 0U on both. Signed
// enum b vs plain 0 never warns. Equality rows never warn.
// SafeC enums are i32-typed (explicit discriminants dropped by emitter:
// A_a=0 is implicit 0 anyway; B_a=-1 becomes implicit order - value -1
// carried as i32 const b_val) and comparisons need explicit casts
// (mixed arithmetic E300), so each comparison row is computed in the
// helpers cmp_u(x, z, op, dir) (c_uint operands) and cmp_s(x, op, dir)
// (i32 against 0) with the operand lifted exactly as C promotes it: `a vs 0` with unsigned enum A promotes a to
// unsigned int (c_uint) - rows a0_*; `a/b vs 0U` promote both to c_uint
// - rows aU_*/bU_*; signed `b vs 0` stays i32 (b=-1): rows b0_*.
// Literal casts are E314, so c_uint zeros come from typed locals.
// Helpers return 1/0 for the comparison; main asserts the truth table:
//   unsigned x (a=0 cast c_uint, bU: (c_uint)-1 = 4294967295):
//     fwd vs 0: == != < <= > >= ; rev:
//   a0 (a=0):  fwd 1 0 0 1 0 1 ; rev 1 0 0 1 0 1 (x==0)
//   aU (a=0 vs 0U): same 1 0 0 1 0 1 / 1 0 0 1 0 1
//   b0 (b=-1 signed): fwd 0 1 1 1 0 0 ; rev 0 1 0 0 1 1
//   bU (b=(c_uint)-1): fwd 0 1 0 0 1 1 ; rev 0 1 1 1 0 0
// The always-false/always-true classification clang warns about is thus
// the `x<0`/`x>=0`-family rows of the unsigned helpers, checked here for
// a literal 0 operand (c_uint < 0 is always false by construction).
// main in upstream returns 1 (fall-through of its `return 0` guards);
// this main returns the mismatch count. Enum param shapes kept via the
// enum items; PR-style discriminants: A_a=0 / B_a=-1 noted above.
enum A { A_a }
enum B { B_a }

fn cmp_u(x: c_uint, z: c_uint, op: i32, dir: i32) -> i32 {
    var lhs: c_uint = x;
    var rhs: c_uint = z;
    if (dir == 1) { lhs = z; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cmp_s(x: i32, op: i32, dir: i32) -> i32 {
    var lhs: i32 = x;
    var rhs: i32 = 0;
    if (dir == 1) { lhs = 0; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a: A = A.A_a;
    var b: B = B.B_a;
    var av: i32 = a as i32;
    var bneg: i32 = -1;
    var zeroi: i32 = 0;
    var zu: c_uint = zeroi as c_uint;
    var au: c_uint = av as c_uint;
    var bu: c_uint = bneg as c_uint;
    var bv: i32 = bneg;
    // a vs 0 (unsigned enum): a==0
    if (cmp_u(au, zu, 0, 0) != 1) { bad += 1; }
    if (cmp_u(au, zu, 1, 0) != 0) { bad += 1; }
    if (cmp_u(au, zu, 2, 0) != 0) { bad += 1; }
    if (cmp_u(au, zu, 3, 0) != 1) { bad += 1; }
    if (cmp_u(au, zu, 4, 0) != 0) { bad += 1; }
    if (cmp_u(au, zu, 5, 0) != 1) { bad += 1; }
    if (cmp_u(au, zu, 2, 1) != 0) { bad += 1; }
    if (cmp_u(au, zu, 3, 1) != 1) { bad += 1; }
    if (cmp_u(au, zu, 4, 1) != 0) { bad += 1; }
    // a vs 0U: identical (promoted to unsigned int either way)
    if (cmp_u(au, zu, 0, 1) != 1) { bad += 1; }
    if (cmp_u(au, zu, 1, 1) != 0) { bad += 1; }
    if (cmp_u(au, zu, 5, 1) != 1) { bad += 1; }
    // b vs 0 (signed enum, b=-1): no warnings upstream
    if (cmp_s(bv, 0, 0) != 0) { bad += 1; }
    if (cmp_s(bv, 1, 0) != 1) { bad += 1; }
    if (cmp_s(bv, 2, 0) != 1) { bad += 1; }
    if (cmp_s(bv, 3, 0) != 1) { bad += 1; }
    if (cmp_s(bv, 4, 0) != 0) { bad += 1; }
    if (cmp_s(bv, 5, 0) != 0) { bad += 1; }
    if (cmp_s(bv, 2, 1) != 0) { bad += 1; }
    if (cmp_s(bv, 4, 1) != 1) { bad += 1; }
    if (cmp_s(bv, 5, 1) != 1) { bad += 1; }
    // b vs 0U (b promoted to unsigned int = 4294967295): warns as unsigned
    if (cmp_u(bu, zu, 0, 0) != 0) { bad += 1; }
    if (cmp_u(bu, zu, 1, 0) != 1) { bad += 1; }
    if (cmp_u(bu, zu, 2, 0) != 0) { bad += 1; }
    if (cmp_u(bu, zu, 3, 0) != 0) { bad += 1; }
    if (cmp_u(bu, zu, 4, 0) != 1) { bad += 1; }
    if (cmp_u(bu, zu, 5, 0) != 1) { bad += 1; }
    if (cmp_u(bu, zu, 2, 1) != 1) { bad += 1; }
    if (cmp_u(bu, zu, 3, 1) != 1) { bad += 1; }
    if (cmp_u(bu, zu, 4, 1) != 0) { bad += 1; }
    if (cmp_u(bu, zu, 5, 1) != 0) { bad += 1; }
    // b unused-as-enum sanity: enum value itself is implicit 0
    if (b as i32 != 0) { bad += 1; }
    return bad;
}
