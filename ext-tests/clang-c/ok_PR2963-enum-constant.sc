// source: refs/rust/src/llvm-project/clang/test/Sema/PR2963-enum-constant.c
// tags: sema
// review: fixed the c-note names ISS-193 for the const-shift initialiser; the 256 literal stays
// c-note: upstream warns that SOME_VALUE's initializer is not an integer
// constant expression, because it casts a floating value. SafeC: the two
// anonymous enums become consts (an anonymous enum is not accepted at item
// level), the macro becomes a fn, and SOME_VALUE is computed at run time
// instead of as an enum constant, which is the same value (25).
// SHORT_FIXED_ONE is written as 256 because a const initializer cannot be a
// shift yet: `const SHORT_FIXED_ONE: i32 = 1 << SHORT_FIXED_FRACTIONAL_BITS;`
// passes `safec check` but emits the shift helper as a static initialiser,
// so the C compiler rejects it ("initializer element is not constant",
// ISS-193). main is added for the run-mode area.
type short_fixed = c_short;

const SHORT_FIXED_FRACTIONAL_BITS: i32 = 8;
const SHORT_FIXED_ONE: i32 = 256;

fn float_to_short_fixed(f: f64) -> short_fixed {
    return (f * (SHORT_FIXED_ONE as f64)) as short_fixed;
}

fn main() -> i32 {
    var some_value: short_fixed = float_to_short_fixed(0.1);
    if (some_value as i32 != 25) {
        return 1;
    }
    return 0;
}
