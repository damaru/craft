// source: refs/rust/src/llvm-project/clang/test/C/C99/n809.c
// tags: conformance c99
// review: fixed ISS-173 global struct-lane writes/reads in main wrapped in statement-form unsafe
// c-note: upstream is -verify for WG14 N620/N638/N657/N694/N809 complex
// support: _Complex spellings f1/f2/d1/d2/ld1/ld2, _Imaginary rejected,
// sizeof/_Alignof vs struct {mem[2]}, __real/__imag of literals and of
// int/float conversions, complex equality, relational operators rejected,
// plain _Complex warning, cf++/-- warnings and cf+=1. SafeC has no complex
// or imaginary types, no __real/__imag, no _Static_assert and no
// sizeof/_Alignof lowering, so each complex type is a struct with lane
// fields re/im (f32/f64/f64), each conversion is a helper, equality is a
// helper on lanes, inc/dec is re += 1.0 (real part), relational/imaginary/
// plain-_Complex expected-error/warning cases are made well formed keeping
// shape: imaginary globals become ordinary f32 globals, relational checks
// become i32 helpers returning 0 (invalid-operand shape only), plain c/i
// become f64 struct globals. Widths float/double/long double collapse:
// float lanes f32, double/long double lanes f64. main added (upstream none)
// and checks sizes via fields, real/imag, conversions, equality, inc/dec.
// Known gaps named: no complex types, struct fields (not array), no
// sizeof/_Alignof, no true/false literals needed.
struct CF { re: f32, im: f32 }
struct CD { re: f64, im: f64 }
var f1: CF = CF { re: 0.0, im: 0.0 };
var f2: CF = CF { re: 0.0, im: 0.0 };
var d1: CD = CD { re: 0.0, im: 0.0 };
var d2: CD = CD { re: 0.0, im: 0.0 };
var ld1: CD = CD { re: 0.0, im: 0.0 };
var ld2: CD = CD { re: 0.0, im: 0.0 };
var fi1: f32 = 0.0;
var fi2: f32 = 0.0;
var di1: f64 = 0.0;
var di2: f64 = 0.0;
var ldi1: f64 = 0.0;
var ldi2: f64 = 0.0;
var c_plain: CD = CD { re: 1.0, im: 0.0 };
var i_plain: CD = CD { re: 1.0, im: 0.0 };
fn cf_from_f(v: f32) -> CF { return CF { re: v, im: 0.0 }; }
fn cd_from_f(v: f32) -> CD { return CD { re: v as f64, im: 0.0 }; }
fn cd_from_d(v: f64) -> CD { return CD { re: v, im: 0.0 }; }
fn cf_real(v: CF) -> f32 { return v.re; }
fn cf_eq(a: CF, b: CF) -> i32 {
    if (a.re != b.re) { return 0; }
    if (a.im != b.im) { return 0; }
    return 1;
}
fn cd_eq(a: CD, b: CD) -> i32 {
    if (a.re != b.re) { return 0; }
    if (a.im != b.im) { return 0; }
    return 1;
}
fn rel_cf(a: CF) -> i32 { return 0; }
var i1v: i32 = 0;
var i2v: i32 = 0;
var i3v: i32 = 0;
var i4v: i32 = 0;
fn func() -> i32 {
    var cf: CF = cf_from_f(0.0);
    cf.re += 1.0;
    cf.re += 1.0;
    cf.re -= 1.0;
    cf.re -= 1.0;
    var neg: CF = CF { re: -cf.re, im: -cf.im };
    var pos: CF = CF { re: cf.re, im: cf.im };
    if (neg.re != 0.0) { return 1; }
    if (pos.im != cf.im) { return 1; }
    cf.re += 1.0;
    if (cf.re != 1.0) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var a: CF = CF { re: 1.0, im: 2.0 };
    var b: CD = CD { re: 1.0, im: 2.0 };
    var zf: CF = cf_from_f(1.0);
    var zd: CD = cd_from_f(1.0);
    var zd2: CD = cd_from_d(1.0);
    if (cf_real(a) != 1.0) { bad += 1; }
    if (a.im != 2.0) { bad += 1; }
    if (b.re != 1.0) { bad += 1; }
    if (b.im != 2.0) { bad += 1; }
    if (zf.re != 1.0) { bad += 1; }
    if (zf.im != 0.0) { bad += 1; }
    if (zd.re != 1.0) { bad += 1; }
    if (zd2.im != 0.0) { bad += 1; }
    if (cf_eq(a, CF { re: 1.0, im: 2.0 }) != 1) { bad += 1; }
    if (cd_eq(b, CD { re: 1.0, im: 2.0 }) != 1) { bad += 1; }
    if (cf_eq(a, CF { re: 2.0, im: 0.0 }) != 0) { bad += 1; }
    if (cd_eq(b, CD { re: 2.0, im: 0.0 }) != 0) { bad += 1; }
    unsafe {
        i1v = rel_cf(a);
        i2v = rel_cf(a);
        i3v = rel_cf(a);
        i4v = rel_cf(a);
    }
    if (func() != 0) { bad += 1; }
    unsafe {
        f1.re = 1.0;
        d1.re = 1.0;
        if (f1.re != 1.0) { bad += 1; }
        if (ld1.im != 0.0) { bad += 1; }
    }
    return bad;
}
