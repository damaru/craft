// source: refs/rust/src/llvm-project/clang/test/C/C99/n736.c
// tags: conformance c99
// review: ok
// c-note: upstream (#if/#error preprocessor arithmetic, expected-warning
// only on the two signed-overflow branches) checks intmax_t/uintmax_t are
// long long sized. SafeC has no preprocessor conditionals or __INTMAX_MAX__
// macros, so intmax_t/uintmax_t are typed locals c_longlong/c_ulonglong
// initialised with the upstream literal values (9223372036854775807 max,
// all-ones 18446744073709551615) and the #if relationships become runtime
// if-checks returning the branch number on failure. The well-formed
// branches are kept: adding 0 to max/min/all-ones is identity, unsigned
// all-ones+1 wraps to 0 and 0-1 wraps to all-ones (verified silently
// wrapping in SafeC, no trap). The two signed-overflow #if branches are
// kept as expressions (max+1 wraps to min, -max-2 wraps to max) but their
// upstream expected-warning has no SafeC equivalent and is dropped; the
// identity branch becomes the c_longlong minimum -__INTMAX_MAX__-1 built
// as -max-1 so no out-of-range literal appears. fn main is added because
// the C test has none.
fn main() -> i32 {
    var mx: c_longlong = 9223372036854775807;
    var one_ll: c_longlong = 1;
    var zero_ll: c_longlong = 0;
    var mn: c_longlong = -mx - one_ll;
    var umx: c_ulonglong = 18446744073709551615;
    var one_u: c_ulonglong = 1;
    var zero_u: c_ulonglong = 0;
    if (mx != mx + zero_ll) { return 1; }
    if (mn != -mx - one_ll) { return 2; }
    if (umx != mx as c_ulonglong * 2 + one_u) { return 3; }
    if ((mx + zero_ll) != mx) { return 4; }
    if ((mn + zero_ll) != mn) { return 5; }
    if ((umx + zero_u) != umx) { return 6; }
    if ((umx + one_u) != zero_u) { return 7; }
    if ((zero_u - one_u) != umx) { return 8; }
    if ((mx + one_ll) != mn) { return 9; }
    var negmx: c_longlong = -mx;
    var two_ll: c_longlong = 2;
    if ((negmx - two_ll) != mx) { return 10; }
    return 0;
}
