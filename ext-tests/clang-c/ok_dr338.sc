// source: refs/rust/src/llvm-project/clang/test/C/drs/dr338.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream expects -Wuninitialized for `unsigned char uc; return
// uc+1>=0;` and lives alone because that analysis does not run with other
// errors. SafeC requires values, so uc is zero-initialised deliberately
// (var uc: c_uchar = 0) and the expression is kept with explicit cast
// because mixed int arithmetic is E300: ((uc as i32)+1)>=0 is true.
// dr338 kept as a function returning i32 (its C return, 0/1 as i32 since
// bool locals do not lower); main added (C has a dr338 fn, no main).
fn dr338() -> i32 {
    var uc: c_uchar = 0;
    if (((uc as i32) + 1) >= 0) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr338() != 1) { bad += 1; }
    return bad;
}
