// source: refs/rust/src/llvm-project/clang/test/Sema/array-size-64.c
// tags: sema
// review: ok; the i64-only workaround is the literal-cast gap filed as ISS-170
// c-note: upstream -verify on LP64: int[2147483647U][2147483647U] and
// int[1073741825U-1U][2147483647U] are "array is too large", typedef
// char[1LL<<61] too large, (long long)sizeof(a)-1 accepted. ok_ must check
// clean and build/run, so huge arrays cannot be materialised: keep dimension
// arithmetic as i64 scalars and tiny [1] representatives, checking the
// product-exceeds-limit predicate instead of allocating. i64 only: literal
// `as c_uint`/`as c_ulonglong` casts are E314 (gap) and big literals overflow
// i32, so dims are i64 locals (1LL<<61 via typed-local shift: item const
// initializer cannot be a shift). main added; -fsyntax-only.
fn f() -> i32 {
    var d1: i64 = 2147483647;
    var d2: i64 = 2147483647;
    var bad: i32 = 0;
    var p1: i64 = d1 * d2;
    var half: i64 = 2305843009213693952;
    if (p1 < half) { bad += 1; }
    var e1: i64 = 1073741825;
    var e2: i64 = e1 - 1;
    var lim: i64 = 1073741824;
    if (e2 < lim) { bad += 1; }
    var a: [1]i32 = [0];
    return bad + a[0];
}

fn pr8256() -> i32 {
    var one: i64 = 1;
    var big: i64 = one << 61;
    var bad: i32 = 0;
    if (big < 0) { bad += 1; }
    var sz: i64 = big - 1;
    if (sz < 0) { bad += 1; }
    var repr: [1]i32 = [0];
    return bad + repr[0];
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 0) { bad += 1; }
    if (pr8256() != 0) { bad += 1; }
    return bad;
}
