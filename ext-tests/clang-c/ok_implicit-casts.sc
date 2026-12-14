// source: refs/rust/src/llvm-project/clang/test/Parser/implicit-casts.c
// tags: parser
// review: fixed float global x_glob stays var (ISS-184) and the stale as-c_char note is corrected
// c-note: upstream (-verify -pedantic) has _Complex double X assigned 5,
// int-to-double and int-to-complex assignments and calls, one expected
// error (test3: `a[0] = test3;` assigning a function to int), and
// short/int x += char cases. SafeC: no complex type, so _Complex double
// becomes f64 (its real part); every int<->float and char conversion is
// an explicit `as` (mixed int arithmetic is E300); assigning to a
// parameter is E003, so test1's `X = 5` is a returned value and
// test4/test5 return the sum instead of assigning through the parameter
// (test4 uses a c_short local, test5 an i32); test3's error assignment
// of the function designator itself becomes well formed by storing a
// call result 0 in a[0] (calling test3 recursively would diverge, and a
// function designator does not lower to an integer). Added main for run
// mode (upstream has none).
var x_glob: f64 = 0.0;
const y_glob: i32 = 0;
const x_short: c_short = 0;

fn test1(c: i32) -> f64 {
    var v: f64 = c as f64;
    return v;
}

fn test2(ia: i32) -> f64 {
    var d: f64 = ia as f64;
    var a: f64 = 5.0;
    var sink: f64 = test1(a as i32);
    sink = sink + a;
    sink = sink + d;
    return sink;
}

fn test3() -> i32 {
    var a: [2]i32 = [0, 0];
    a[0] = test1(0) as i32;
    return a[0];
}

fn test4(c: i32) -> c_short {
    var r: c_short = ((x_short as i32) + c) as c_short;
    return r;
}

fn test5(c: i32) -> i32 {
    return y_glob + c;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(5) != 5.0) { bad += 1; }
    if (test2(0) != 10.0) { bad += 1; }
    if (test3() != 0) { bad += 1; }
    if ((test4(1) as i32) != 1) { bad += 1; }
    if (test5(1) != 1) { bad += 1; }
    return bad;
}
