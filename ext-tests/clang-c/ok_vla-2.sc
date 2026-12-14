// source: refs/rust/src/llvm-project/clang/test/Sema/vla-2.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -pedantic; the three functions
// exist only to exercise warning emission inside a potentially-evaluated
// sizeof/__typeof over a VLA type reached through a comma expression and a
// null pointer cast: `(int)sizeof *(0 << 32,(int(*)[n])0)`,
// `__typeof(*(0 << 32,(int(*)[n])0)) x`, and `(void)*(int(*)[(0 << 32,n)])0`.
// The two expected-warnings (shift count >= width of type; left operand of
// comma operator has no effect) are dropped so the ok_ file checks clean.
// SafeC has no VLA type, no pointer-to-VLA type, no potentially-evaluated
// dereference and no comma expression, and dereferencing a local ptr does
// not lower (known gap), so the well-formed remainders keep the shape:
// PotentiallyEvaluatedSizeofWarn(n) returns 0, the constant left operand of
// the upstream comma expression, since the size itself cannot be named;
// PotentiallyEvaluatedTypeofWarn and PotentiallyEvaluatedArrayBoundWarn
// become empty void helpers (the `(void)x` cast and the `(void)*...`
// dereference both vanish, and nothing is assigned to their parameters).
// n is unused, as in C. main is added (the C test has none) and calls all
// three with a dummy 0.
fn PotentiallyEvaluatedSizeofWarn(n: i32) -> i32 { return 0; }

fn PotentiallyEvaluatedTypeofWarn(n: i32) -> void {}

fn PotentiallyEvaluatedArrayBoundWarn(n: i32) -> void {}

fn main() -> i32 {
    if (PotentiallyEvaluatedSizeofWarn(0) != 0) { return 1; }
    PotentiallyEvaluatedTypeofWarn(0);
    PotentiallyEvaluatedArrayBoundWarn(0);
    return 0;
}
