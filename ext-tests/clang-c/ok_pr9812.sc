// source: refs/rust/src/llvm-project/clang/test/Sema/pr9812.c
// tags: sema
// review: fixed the stale c-note line about what main returns
// c-note: upstream is -verify with 3 expected-errors + 3 expected-warnings:
// `bool signed;` (bool macro-expanded to _Bool, and separately typedef'd
// bool) and `_Bool signed;` declare nothing, because _Bool/type-names cannot
// be signed/unsigned. SafeC has no #define bool _Bool macro, bool locals do
// not lower (use i32 0/1), and `signed` as a variable name after a type is
// not a declarable form, so the well-formed ok_ file keeps the shape as
// plain i32 locals named `signed_v` (the C `signed` keyword-statement
// dropped), one per function, each assigned 0 and returned/checked so the
// declaration is live. The upstream errors/warnings are encoded, not emitted.
// main is added for run mode in test2's shape (C main returns 0 with its
// bool-macro body; here it calls test2, which returns signed_v + signed_v2
// = 0, so the exit status is 0).
fn test2() -> i32 {
    var signed_v: i32 = 0;
    var signed_v2: i32 = 0;
    return signed_v + signed_v2;
}
fn main() -> i32 { return test2(); }
