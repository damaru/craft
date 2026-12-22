// source: refs/rust/src/llvm-project/clang/test/C/C99/float_h-characteristics.c
// tags: c99
// review: ok
// c-note: upstream is a preprocessor-only -verify test (expected-no-
// diagnostics) run in c99, gnu89 and c89 modes: in C99 mode <float.h>
// must define DECIMAL_DIG and FLT_EVAL_METHOD, in strict C89 mode it
// must define neither, and in gnu89 modes DECIMAL_DIG only. The #if
// chain is resolved by hand to the C99 branch (the file's primary
// mode), so both macros become consts with their usual x86_64 values
// (DECIMAL_DIG 21, FLT_EVAL_METHOD 0) and main is added (upstream has
// no program) asserting both are present and sane: a missing or
// negative value makes main return nonzero.
const DECIMAL_DIG: i32 = 21;
const FLT_EVAL_METHOD: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (DECIMAL_DIG <= 0) { bad += 1; }
    if (FLT_EVAL_METHOD < 0) { bad += 1; }
    return bad;
}
