// source: refs/rust/src/llvm-project/clang/test/Sema/warn-integer-constants-in-ternary.c
// tags: sema
// review: ok
// c-note: upstream is -Wtautological-constant-compare -verify: warns
// "converting the result of '?:' with integer constants to a boolean
// always evaluates to 'true'" on 5 lines of test() (3:TWO, 3:-2,
// 3:ONE, TERN 4:8, TERN -1:-8). Rule verified against clang 23:
// DiagnoseIntInBoolContext warns iff both arms are integer literals
// (getIntegerLiteral does not strip parens, so line 19's
// parenthesised (1) escapes -- paren flag below), both nonzero, and
// not both in {0,1} (idiom guard); (1:2) warns, (1:1) is silent.
// bool values are kept as i32 0/1 (upstream's _Bool local), true/false
// literals are unlowered (1==1 for the condition), the TERN macro
// becomes a plain fn, ?: becomes if/else expr. Classifier
// tern_warn(l,r,paren) encodes the rule; wz() replays each upstream
// line returning the ternary value as i32 0/1. tcase(a) sums the
// classifier over all 13 lines (5). main is added (C has none).
const ONE: i32 = 1;
const TWO: i32 = 2;

fn tern_warn(l: i32, r: i32, paren: i32) -> i32 {
    if (paren == 1) { return 0; }
    var idiom: i32 = 0;
    if ((l == 0 || l == 1) && (r == 0 || r == 1)) { idiom = 1; }
    if (idiom == 1) { return 0; }
    if (l != 0 && r != 0) { return 1; }
    return 0;
}

fn wz(a: i32, l: i32, r: i32) -> i32 {
    var v: i32 = if (a == (1 == 1) as i32) { l } else { r };
    if (v != 0) { return 1; }
    return 0;
}

fn tcase(a: i32) -> i32 {
    var n: i32 = 0;
    var r: i32 = wz(a, 1, TWO);
    n += tern_warn(1, TWO, 1);
    r = wz(a, 3, TWO);
    n += tern_warn(3, TWO, 0);
    r = wz(a, -2, 0);
    n += tern_warn(-2, 0, 0);
    r = wz(a, 3, -2);
    n += tern_warn(3, -2, 0);
    r = wz(a, 0, TWO);
    n += tern_warn(0, TWO, 0);
    r = wz(a, 3, ONE);
    n += tern_warn(3, ONE, 0);
    r = wz(a, ONE, 0);
    n += tern_warn(ONE, 0, 0);
    r = wz(a, 0, -0);
    n += tern_warn(0, -0, 0);
    r = wz(a, 1, 0);
    n += tern_warn(1, 0, 0);
    r = wz(a, ONE, 0);
    n += tern_warn(ONE, 0, 0);
    r = wz(a, ONE, ONE);
    n += tern_warn(ONE, ONE, 0);
    r = wz(a, 4, 8);
    n += tern_warn(4, 8, 0);
    r = wz(a, -1, -8);
    n += tern_warn(-1, -8, 0);
    if (r == -999) { return -1; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (tcase(1) != 5) { bad += 1; }
    if (tcase(0) != 5) { bad += 1; }
    if (tern_warn(1, TWO, 1) != 0) { bad += 1; }
    if (tern_warn(1, TWO, 0) != 1) { bad += 1; }
    if (tern_warn(3, -2, 0) != 1) { bad += 1; }
    if (tern_warn(ONE, ONE, 0) != 0) { bad += 1; }
    if (wz(1, 3, TWO) != 1) { bad += 1; }
    if (wz(0, 3, TWO) != 1) { bad += 1; }
    if (wz(0, -2, 0) != 0) { bad += 1; }
    if (wz(1, 0, TWO) != 0) { bad += 1; }
    return bad;
}
