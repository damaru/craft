// source: refs/rust/src/llvm-project/clang/test/Parser/altivec-csk-bool.c
// tags: parser
// review: ok
// c-note: expected-no-diagnostics upstream. The C test verifies that `bool`,
// `true` and `false` are context-sensitive keywords and stay usable as
// identifiers in Altivec mode: it typedefs `bool` to an enum with members
// false_value = 0 and true_value = 1, then #defines true/false to them. SafeC
// reserves bool/true/false, so the enum keeps the two members with the same C
// values (0 and 1 by declaration order) and the macro spellings are dropped.
// main is added for the run-mode area.
enum truth { false_value, true_value }

fn bool_like(v: truth) -> i32 {
    return v as i32;
}

fn main() -> i32 {
    var t: truth = truth.true_value;
    var f: truth = truth.false_value;
    return bool_like(t) - bool_like(f) - 1;
}
