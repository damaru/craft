// source: refs/rust/src/llvm-project/clang/test/C/C99/n725.c
// tags: conformance c99
// review: ok
// c-note: upstream is two _Static_asserts (expected-no-diagnostics) on the
// integer-promotion conversions (int)0x80000000U == -2147483648 and
// (unsigned int)-1 == 0xFFFFFFFF. SafeC has no _Static_assert and rejects
// big c_uint literals (E313) and literal `as c_uint` casts (E314), so the
// constants are built from typed locals: 2147483648 as c_uint via an i64
// `1 << 31` shifted local, 0xFFFFFFFF via that value + itself - 1 (no
// literal casts needed), the casts on typed locals. The asserts become
// runtime if-checks returning nonzero on failure; fn main is added because
// the C test has none. Both triples in upstream (i386/x86_64) agree.
fn main() -> i32 {
    var one64: i64 = 1;
    var hi: i64 = one64 << 31;
    var umax_hi: c_uint = hi as c_uint;
    var all64: i64 = hi + hi - 1;
    var umax: c_uint = all64 as c_uint;
    var zero: i32 = 0;
    var one: i32 = 1;
    var conv: i32 = umax_hi as i32;
    var neg1: c_uint = zero as c_uint - one as c_uint;
    if (conv != -2147483647 - 1) { return 1; }
    if (neg1 != umax) { return 2; }
    return 0;
}
