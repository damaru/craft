// source: refs/rust/src/llvm-project/clang/test/Sema/eval-info.c
// tags: sema
// review: fixed added main checking X.a == 1; the emitted C drops the discriminant (ISS-176), which is recorded in the c-note
// c-note: expected-no-diagnostics upstream: the file only declares an enum with
// an explicit first value, checking that the constant evaluator is not enabled
// by accident. It translates directly; main is added so the file links and
// checks the explicit enumerator value (upstream is -fsyntax-only).  That
// check reads 1 as the C source requires; the program currently exits 1
// because enum discriminants are dropped in the emitted C (ISS-176), which
// does not affect `safec check`.
enum X {
    a = 1,
}

type x = X;

fn main() -> i32 {
    var v: x = X.a;
    if (v as i32 != 1) { return 1; }
    return 0;
}
