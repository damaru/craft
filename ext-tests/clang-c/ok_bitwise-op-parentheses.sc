// source: refs/rust/src/llvm-project/clang/test/Sema/bitwise-op-parentheses.c
// tags: sema parentheses
// review: ok
// c-note: SILENCE config is expected-no-diagnostics upstream; the -Wbitwise-op-parentheses warnings/fix-its are diagnostics only. SafeC rejects chaining two different bitwise operators without parentheses (E108) and mixed bitwise precedence differs, so every expression is fully parenthesized in C precedence order: (i & i) | i, i | (i & i), (i ^ i) | i, i | (i ^ i), (i & i) ^ i, i ^ (i & i). c_uint-typed local/helper used (0 as c_uint is E314, so literal via typed local). main added calling the function (C has none); on 5 the first four expressions give 5 and the last two give 0, so the returned value is 0, which main asserts.
fn bitwise_op_parentheses(i: c_uint) -> c_uint {
    var r: c_uint = (i & i) | i;
    r = i | (i & i);
    r = (i ^ i) | i;
    r = i | (i ^ i);
    r = (i & i) ^ i;
    r = i ^ (i & i);
    return r;
}
fn main() -> i32 {
    var i: c_uint = 5;
    var r: c_uint = bitwise_op_parentheses(i);
    if (r != 0) { return 1; }
    return 0;
}
