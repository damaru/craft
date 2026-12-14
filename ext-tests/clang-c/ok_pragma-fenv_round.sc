// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-fenv_round.c
// tags: parser
// review: ok
// c-note: upstream is -verify syntax-only with -fexperimental-strict-floating-point
// and -Wignored-pragmas: `#pragma STDC FENV_ROUND ON` at file scope is an
// expected-warning (invalid or unsupported rounding mode) and the pragma
// inside func_01 after a statement is expected-error (pragma can only appear
// at file scope or at the start of a compound statement) plus
// expected-warning. SafeC has no preprocessor pragmas at all, so both pragmas
// are dropped and the function body is kept; the misplaced pragma is moved to
// the start of the compound statement conceptually (the second return is
// reached immediately, with no intervening statement). The C expression
// `x + y` mixes int and float, which is E300 in SafeC, so x is cast
// explicitly: `(x as f32) + y`. main is added for run mode (upstream is
// -fsyntax-only) and checks both branches.
fn func_01(x: i32, y: f32) -> f32 {
    if (x != 0) {
        return y + 2.0;
    }
    return (x as f32) + y;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (func_01(0, 3.0) != 3.0) { bad += 1; }
    if (func_01(1, 3.0) != 5.0) { bad += 1; }
    return bad;
}
