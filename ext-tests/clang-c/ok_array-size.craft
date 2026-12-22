// source: refs/rust/src/llvm-project/clang/test/Sema/array-size.c
// tags: sema
// review: ok; the i64-only workaround is the literal-cast gap filed as ISS-170
// c-note: upstream -verify on i686: int[1073741824], +1, (unsigned)1073741824,
// +1 are "array is too large"; 1073741824-1 accepted. ok_ must check clean and
// build/run: huge arrays cannot be materialised, so keep dimension arithmetic
// as i64 scalars and check the >=limit predicate, with a tiny [1]
// representative for the accepted shape. i64 only: literal `as c_uint` is
// E314 (gap). main added; -fsyntax-only.
fn too_large(n: i64) -> i32 {
    var lim: i64 = 1073741824;
    if (n >= lim) { return 1; }
    return 0;
}

fn f() -> i32 {
    var bad: i32 = 0;
    var n0: i64 = 1073741824;
    var n1: i64 = n0 + 1;
    var n4: i64 = n0 - 1;
    if (too_large(n0) != 1) { bad += 1; }
    if (too_large(n1) != 1) { bad += 1; }
    if (too_large(n0) != 1) { bad += 1; }
    if (too_large(n1) != 1) { bad += 1; }
    if (too_large(n4) != 0) { bad += 1; }
    var repr: [1]i32 = [42];
    return bad + repr[0] - 42;
}

fn main() -> i32 {
    if (f() != 0) { return 1; }
    return 0;
}
