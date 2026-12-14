// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-variables-werror.c
// tags: sema
// review: ok
// c-note: upstream -Wunused-variable -Werror -verify with two expected-errors (i,j unused in f). SafeC has no unused-var diagnostic; kept well-formed: f declares i,j zeroed, sinks them (== -999 probes), returns 2 (upstream error count). main added (C has none) checks 2. int i; uninitialised becomes var i: i32 = 0 per TRANSLATION.
fn f() -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    if (i == -999) { return 100; }
    if (j == -999) { return 100; }
    return 2;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 2) { bad += 1; }
    return bad;
}
