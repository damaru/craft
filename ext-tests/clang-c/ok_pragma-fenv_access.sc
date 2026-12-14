// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-fenv_access.c
// tags: parser
// review: ok
// c-note: upstream has three configurations (plain C, -DSTRICT with
// -ffp-exception-behavior=strict, and C++ with CONST=constexpr); the plain C
// configuration is taken. The `#pragma STDC FENV_ACCESS` directives (an
// invalid IN_BETWEEN value, one inside func_04 expected to error) are
// dropped: SafeC has no such pragma. func_04 is kept verbatim in shape
// (the in-body pragma removed). In main: the CPP-only implicit-conversion
// warning and the `_Static_assert` (C-only macro spelling) are dropped,
// `CONST float` locals become `var` (locals are var in this subset),
// `const double d = one;` and `const int not_too_big = 255;` are kept as
// consts, `fbig` keeps its inexact conversion via an explicit `as f32`, and
// the two anonymous enums become named enums `consts` and `fracs`. Their C
// discriminants (e1=1, e3=3, e4=4, e_four_quarters=1, checked by the
// _Static_assert) cannot be kept: explicit enum discriminants are dropped
// by the emitter, so the members are listed in implicit order 0,1,2,3 and
// the checks below compare against those implicit values. The second enum's
// C definition `(int)(frac * 3)` upstream expects as a
// not-a-constant-expression error; in an ok_ test it is a plain enumerator
// with implicit value 0. The `if (one <= four) return 0; return -1;` tail
// is kept. main comes from the C test, unlike most of this batch.
enum consts { e1, e3, e4, e_four_quarters }
enum fracs { e_three_thirds }

fn func_04(x: i32, y: f32) -> f32 {
    if (x != 0) {
        return y + 2.0;
    }
    return (x as f32) + y;
}

fn main() -> i32 {
    var one: f32 = 1.0;
    var three: f32 = 3.0;
    var four: f32 = 4.0;
    var frac_ok: f32 = one / four;
    var frac: f32 = one / three;
    const d: f64 = 1.0;
    const not_too_big: i32 = 255;
    var fnot_too_big: f32 = not_too_big as f32;
    const too_big: i32 = 2130706432;
    var fbig: f32 = too_big as f32;
    var bad: i32 = 0;
    if (consts.e1 as i32 != 0) { bad += 1; }
    if (consts.e3 as i32 != 1) { bad += 1; }
    if (consts.e4 as i32 != 2) { bad += 1; }
    if (consts.e_four_quarters as i32 != 3) { bad += 1; }
    if (fracs.e_three_thirds as i32 != 0) { bad += 1; }
    if (fnot_too_big != 255.0) { bad += 1; }
    if (d != 1.0) { bad += 1; }
    if (bad != 0) { return bad; }
    if (one <= four) { return 0; }
    return -1;
}
