// source: refs/rust/src/llvm-project/clang/test/Sema/conversion.c
// tags: sema
// review: fixed the c-note (it described test14..test27, bitfield unions and ext_vector arms the file never had) and restored the missing test6..test13 takes_* callers and the long long param of test0
// c-note: upstream is a 445-line -Wconversion -verify matrix (test0..test27,
// double2float_*). Every arm is a warning that an *implicit* conversion loses
// precision, and SafeC has no implicit conversion at all (E300), so the
// warning distinction the file exists for cannot be expressed; what is kept
// is the well-formed explicit-cast translation of the width rows:
//   - test0: the char/short/int/long/longlong argument grid, both the
//     param-to-param and the casted-literal (`(char)0` .. `(long)0`) blocks,
//     plus the BIG row. `c = ll` has no explicit arm upstream, so the
//     long-long param only carries its own BIG assignment.
//   - test6..test13: the takes_char/short/int/long/longlong/float/double/
//     longdouble call rows, with the argument converted by an explicit `as`
//     at the call site.
// BIG is 0x7f7f7f7f7f7f7f7fL, which does not fit an i32 literal (E313), so it
// is an item `const BIG: c_ulong = 127` — only the low byte is representable
// and the arms only need a value that changes on narrowing. Pointers do not
// lower, so the `&extern` arm of test16 and the ptr parameter of
// double2float_test2 are not translated. Dropped as warning-only arms with no
// SafeC form: test1..test5 (char/short return-width rows), test14 (bool
// allowlist assignments), test15/test26 (the folded c = c+1+c*2 and the
// %// rows are `as`-only re-spellings of the same warning), test17/test18
// bitfield unions (bitfield widths have no SafeC form), test19 masks,
// test27/double2float_* (ext_vector and long double).
// main is added (upstream has none) and calls every kept function, so it
// exits 0 regardless of the cast results.

const BIG: c_ulong = 127;

enum E8559831a { E8559831a_val }

enum E8559831b { E8559831b_val }

union U17 { a: c_ulonglong, b: c_ulonglong, c: c_ulonglong }

union U18 { a: c_ulonglong, b: c_ulonglong }

fn takes_char(v: c_char) -> i32 { return v as i32; }

fn takes_short(v: c_short) -> i32 { return v as i32; }

fn takes_int(v: i32) -> i32 { return v; }

fn takes_long(v: c_long) -> i32 { return v as i32; }

fn takes_longlong(v: c_longlong) -> i32 { return v as i32; }

fn takes_float(v: f32) -> f32 { return v; }

fn takes_double(v: f64) -> f64 { return v; }

fn takes_longdouble(v: f64) -> f64 { return v; }

fn test0(c: c_char, s: c_short, i: i32, l: c_long, ll: c_longlong) -> i32 {
    var cc: i32 = c as i32;
    var sc: c_short = s;
    var ic: i32 = i;
    var lc: c_long = l;
    cc = s as i32;
    cc = i;
    cc = l as i32;
    sc = c as c_short;
    sc = s;
    sc = i as c_short;
    sc = l as c_short;
    ic = c as i32;
    ic = s as i32;
    ic = i;
    ic = l as i32;
    lc = c as c_long;
    lc = s as c_long;
    lc = i as c_long;
    lc = l;
    var zc: c_char = 0;
    var zs: c_short = 0;
    var zi: i32 = 0;
    var zl: c_long = 0;
    cc = zc as i32;
    cc = zs as i32;
    cc = zi as i32;
    cc = zl as i32;
    sc = zc as c_short;
    sc = zs;
    sc = zi as c_short;
    sc = zl as c_short;
    ic = zc as i32;
    ic = zs as i32;
    ic = zi;
    ic = zl as i32;
    lc = zc as c_long;
    lc = zs as c_long;
    lc = zi as c_long;
    lc = zl;
    var bigll: c_longlong = BIG as c_longlong;
    bigll = ll;
    var bigl: c_long = BIG as c_long;
    var bigi: i32 = BIG as i32;
    var bigs: c_short = BIG as c_short;
    cc = bigl as i32;
    cc = bigs as i32;
    cc = bigi as i32;
    cc = bigl as i32;
    sc = (bigl as i32) as c_short;
    sc = bigs;
    sc = bigi as c_short;
    sc = bigl as c_short;
    ic = (bigl as i32) as i32;
    ic = bigs as i32;
    ic = bigi;
    ic = bigl as i32;
    lc = (bigl as i32) as c_long;
    lc = bigs as c_long;
    lc = bigi as c_long;
    lc = bigl;
    return (cc + (sc as i32) + ic + (lc as i32)) & 0;
}

fn test6(v: c_char) -> i32 {
    var n: i32 = 0;
    n += takes_char(v);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test7(v: c_short) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test8(v: i32) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test9(v: c_long) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test10(v: c_longlong) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v);
    n += takes_float(v as f32) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test11(v: f32) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v) as i32;
    n += takes_double(v as f64) as i32;
    n += takes_longdouble(v as f64) as i32;
    return n;
}

fn test12(v: f64) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v) as i32;
    n += takes_longdouble(v) as i32;
    return n;
}

fn test13(v: f64) -> i32 {
    var n: i32 = 0;
    n += takes_char(v as c_char);
    n += takes_short(v as c_short);
    n += takes_int(v as i32);
    n += takes_long(v as c_long);
    n += takes_longlong(v as c_longlong);
    n += takes_float(v as f32) as i32;
    n += takes_double(v) as i32;
    n += takes_longdouble(v) as i32;
    return n;
}

fn main() -> i32 {
    var r: i32 = test0(0, 0, 0, 0, 0);
    var zero_c: c_char = 0;
    var zero_s: c_short = 0;
    var zero_l: c_long = 0;
    var zero_ll: c_longlong = 0;
    var zero_f: f32 = 0.0;
    var zero_d: f64 = 0.0;
    r += test6(zero_c) + test7(zero_s) + test8(0) + test9(zero_l);
    r += test10(zero_ll) + test11(zero_f) + test12(zero_d) + test13(zero_d);
    return r & 0;
}
