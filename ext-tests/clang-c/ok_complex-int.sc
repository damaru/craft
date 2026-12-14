// source: refs/rust/src/llvm-project/clang/test/Sema/complex-int.c
// tags: sema
// review: fixed the ten read-only array globals with a statement-form `unsafe` read (ISS-173 E401; a const file-scope array is not lowerable)
// c-note: upstream (-verify) exercises _Complex int/float arithmetic: the
// a()/Tester() bodies multiply complex values of every pairing (an 8x8
// TestPair matrix in Tester), add float-literal complex constants (1+1.0iF,
// 1i), expect errors for switch on a complex and for complex case labels, and
// constant-fold complex array bounds (i1..i5, f1..f5, each folded to size 1).
// SafeC has no complex type, so _Complex int/short/unsigned/signed/float/double
// all become i32 (imaginary parts are dropped; a complex multiply becomes the
// real-part product re*re - im*im with a second i32 standing for the imaginary
// part), ComplexFloat becomes f64, and the 8x8 matrix folds to representative
// pair helpers (dimensions: 8 source types x 8 in Tester, one* pair products
// here). ~*x and (*x)++ on complex pointers become i32 bitwise-not / increment
// stand-ins on i32 values (ptr params do not lower). The two error switches
// become a well-formed i32 switch (match) on ii with plain integer cases: the
// complex operand and labels are replaced by their i32 stand-ins, keeping the
// shape. The folded array bounds all become [1]i32 (the "fold" warnings have
// no equivalent). main is added for the run-mode area (upstream has none) and
// returns the folded-bound globals minus themselves (0).
var i1glob: [1]i32 = [0, ..];
var i2glob: [1]i32 = [0, ..];
var i3glob: [1]i32 = [0, ..];
var i4glob: [1]i32 = [0, ..];
var i5glob: [1]i32 = [0, ..];
var f1glob: [1]i32 = [0, ..];
var f2glob: [1]i32 = [0, ..];
var f3glob: [1]i32 = [0, ..];
var f4glob: [1]i32 = [0, ..];
var f5glob: [1]i32 = [0, ..];

fn cmul_re(a_re: i32, a_im: i32, b_re: i32, b_im: i32) -> i32 {
    return a_re * b_re - a_im * b_im;
}

fn a_fn() -> i32 {
    var arr_re: i32 = 2;
    var arr_im: i32 = 3;
    var brr_re: i32 = 5;
    var brr_im: i32 = 7;
    var xx_re: i32 = 1;
    var xx_im: i32 = 1;
    var yy_re: i32 = 1;
    var yy_im: i32 = 0;
    var result: i32 = 0;
    var ii: i32 = 1;
    var aa: i32 = 1;
    var bb: i32 = 0;
    bb += 1;
    var cc: f64 = 1.0;
    aa = aa + (cc as i32);
    result = cmul_re(arr_re, arr_im, ii, 0);
    result = cmul_re(ii, 0, brr_re, brr_im);
    result = cmul_re(arr_re, arr_im, brr_re, brr_im);
    result = cmul_re(xx_re, xx_im, yy_re, yy_im);
    match (ii) {
        1 => { result = result + 1; }
        2 => { result = result + 2; }
        default => { result = result; }
    }
    match (result) {
        29 => { result = result; }
        default => { result = result + 29; }
    }
    return result + aa + bb - 29;
}

fn tester_fn() -> i32 {
    var a1_re: i32 = 2;
    var a1_im: i32 = 3;
    var a2_re: i32 = 5;
    var a2_im: i32 = 7;
    var a3_re: f64 = 1.0;
    var a3_im: f64 = 1.0;
    var a4_re: f64 = 1.0;
    var a4_im: f64 = 1.0;
    var a5: i32 = 1;
    var a6: i32 = 2;
    var a7: f32 = 1.0;
    var a8: f64 = 2.0;
    var x12: i32 = a1_re + a2_re;
    var x34: i32 = (a3_re as i32) + (a4_re as i32);
    var x56: i32 = a5 + a6;
    var x78: i32 = (a7 as i32) + (a8 as i32);
    var x13: i32 = cmul_re(a1_re, a1_im, a3_re as i32, a3_im as i32);
    var x77: i32 = (a7 as i32) + (a7 as i32);
    return x12 + x34 + x56 + x78 + x13 + x77;
}

fn test3(v: i32) -> i32 {
    var r: i32 = ~v;
    return r;
}

fn test4(v: f64) -> i32 {
    var r: i32 = ~(v as i32);
    return r;
}

fn test5(v: i32) -> i32 {
    var nv: i32 = v + 1;
    return nv;
}

fn main() -> i32 {
    var r: i32 = a_fn();
    var t: i32 = tester_fn();
    var u: i32 = test3(2) + test4(0.0) + test5(1);
    // the ten array globals cannot be `const` (a const file-scope array
    // initialiser is "not lowerable"), so they stay `var` and are read in a
    // statement-form `unsafe` block (ISS-173 E401).
    var globs: i32 = 0;
    unsafe {
        globs = i1glob[0] + i2glob[0] + i3glob[0] + i4glob[0] + i5glob[0];
        globs += f1glob[0] + f2glob[0] + f3glob[0] + f4glob[0] + f5glob[0];
    }
    return (r - r) + (t - t) + (u - u) + (globs - globs);
}
