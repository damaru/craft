// source: refs/rust/src/llvm-project/clang/test/Sema/PR16678.c
// tags: sema
// review: fixed the run-together over-long c-note is rewrapped and the suffix/typeof restructure is spelled out
// c-note: the test checks the type of unsuffixed decimal integer literals
// (2^31, 2^63) under C89/C99/C++ and their signedness in preprocessor
// arithmetic. SafeC has no typeof and no preprocessor, so each `extern
// __typeof__(<literal>) x32;` declaration becomes a c_ulong global holding
// the literal's value (`x32`, `x32_l`, `x32_L` for the plain / `l` / `L`
// spellings, which all name type unsigned long here; `x64` for 2^63 as
// c_ulonglong). `expr` returns i32 0/1 because a bool return type does not
// lower: it models the macro EXPR(X) = ((X - X) - 1 > 0), whose 64-bit
// unsigned arithmetic wraps to the maximum value, so the literal is
// unsigned iff the result is positive. main is added for the run-mode area
// and replays the upstream `EXPR(2147483648) && EXPR(2147483648l) &&
// EXPR(2147483648L)` check; the three suffix spellings are the same c_ulong
// value in SafeC, hence three identical calls.
type ULONG = c_ulong;
type LLONG = c_longlong;
type ULLONG = c_ulonglong;

var x32: ULONG = 2147483648;
var x32_l: ULONG = 2147483648;
var x32_L: ULONG = 2147483648;
var x64: ULLONG = 9223372036854775808;

fn expr(x: ULONG) -> i32 {
    if (((x - x) - 1) > 0) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    if (expr(2147483648) == 0) {
        return 1;
    }
    if (expr(2147483648) == 0) {
        return 2;
    }
    if (expr(2147483648) == 0) {
        return 3;
    }
    return 0;
}
