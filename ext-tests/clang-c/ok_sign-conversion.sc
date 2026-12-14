// source: refs/rust/src/llvm-project/clang/test/Sema/sign-conversion.c
// tags: sema
// review: ok
// c-note: upstream expects -Wsign-conversion warnings for `unsigned t0 = x`
// (implicit conversion changes signedness) and for the ? operand
// `(t0 == 5 ? x : 0)`. An ok_ file must check clean, so both conversions
// are made explicit with `as c_uint` (SafeC never converts implicitly) and
// the ternary becomes an if/else. `test` is a reserved word so the fn is
// `tfn`; no main upstream so one is added. The shift line calls helper
// `shift1` with a small known count: a literal `1 as c_longlong` cast is
// E314 and a negative runtime shift traps, while C's `1LL << x` with the
// test's negative runtime x would be UB, so the shape is kept with shift
// count 2 (checked result 4).
const U5: c_uint = 5;

fn shift1(x: i32) -> c_longlong {
    var one: c_longlong = 1;
    return one << (x as c_longlong);
}

fn tfn(x: i32) -> c_uint {
    var t0: c_uint = x as c_uint;
    var t1: c_uint = 0;
    var t0v: c_uint = U5;
    if (t0v == U5) { t1 = x as c_uint; } else { t1 = 0; }
    var dummy: i32 = (shift1(2) as i32) - 4;
    return t0 + t1 + (dummy as c_uint);
}

fn main() -> i32 {
    var r: c_uint = tfn(3);
    if ((r as i32) != 6) { return 1; }
    if ((shift1(2) as i32) != 4) { return 2; }
    return 0;
}
