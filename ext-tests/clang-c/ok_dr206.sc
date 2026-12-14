// source: refs/rust/src/llvm-project/clang/test/C/drs/dr206.c
// tags: dr c89 c99 c11 c17
// review: ok
// c-note: upstream is -ast-dump FileCheck-only: passing a
// _Complex float to an unprototyped function does NOT promote it to
// _Complex double (no implicit conversion in the call). SafeC has no
// complex types, so the value is an f64 (re, im) pair (the
// ok_complex-arithmetic idiom) and the unprototyped callee becomes a
// helper taking the pair unchanged and returning 0; the check is
// that the pair arrives unconverted (re stays 1.2, im stays 0). main
// added for run mode (C has none).
fn dr206_unprototyped(fr: f64, fi: f64) -> i32 {
    var bad: i32 = 0;
    if (fr != 1.2) { bad += 1; }
    if (fi != 0.0) { bad += 1; }
    return bad;
}

fn dr206() -> i32 {
    var bad: i32 = 0;
    var re: f64 = 1.2;
    var im: f64 = 0.0;
    if (dr206_unprototyped(re, im) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr206() != 0) { bad += 1; }
    return bad;
}
