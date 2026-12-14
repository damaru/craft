// source: refs/rust/src/llvm-project/clang/test/C/C99/n809_2.c
// tags: conformance c99
// review: ok
// c-note: upstream is -ast-dump FileCheck for complex conversions in func:
// _Complex float 1.0f converted to _Complex double and back, cf+1.0 (to
// _Complex double), cd+1.0f (to _Complex double), cf+1 (to _Complex float),
// and variadic(1, cf) with default promotion NOT applied to complex float.
// SafeC has no complex types, variadic fns, or casts between domains, so
// CF/CD structs with re/im lanes (f32/f64) and explicit helpers cf_to_cd /
// cd_to_cf / cf_add_d / cd_add_f / cf_add_i and variadic2(i32, CF) keep the
// shapes; helpers preserve the other lane unchanged (conversion of real
// part, imag carried), cf_add_d promotes to CD, cd_add_f stays CD,
// cf_add_i stays CF. struct-array field avoided (lane fields), array return
// avoided by returning structs. main added (upstream none) checks lanes.
struct CF { re: f32, im: f32 }
struct CD { re: f64, im: f64 }
fn variadic2(a: i32, v: CF) -> i32 { return a; }
fn cf_to_cd(v: CF) -> CD { return CD { re: v.re as f64, im: v.im as f64 }; }
fn cd_to_cf(v: CD) -> CF { return CF { re: v.re as f32, im: v.im as f32 }; }
fn cf_add_d(v: CF, s: f64) -> CD { return CD { re: (v.re as f64) + s, im: v.im as f64 }; }
fn cd_add_f(v: CD, s: f32) -> CD { return CD { re: v.re + (s as f64), im: v.im }; }
fn cf_add_i(v: CF, s: i32) -> CF { return CF { re: v.re + (s as f32), im: v.im }; }
fn func() -> i32 {
    var cf: CF = CF { re: 1.0, im: 2.0 };
    var cd: CD = CD { re: 0.0, im: 0.0 };
    cd = cf_to_cd(cf);
    cf = cd_to_cf(cd);
    var r1: CD = cf_add_d(cf, 1.0);
    var r2: CD = cd_add_f(cd, 1.0);
    var r3: CF = cf_add_i(cf, 1);
    var bad: i32 = 0;
    if (variadic2(1, cf) != 1) { bad += 1; }
    if (r1.re != 2.0) { bad += 1; }
    if (r2.re != 2.0) { bad += 1; }
    if (r3.re != 2.0) { bad += 1; }
    if (cd.im != 2.0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    if (func() != 0) { return 1; }
    return 0;
}
