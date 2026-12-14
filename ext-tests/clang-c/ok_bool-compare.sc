// source: refs/rust/src/llvm-project/clang/test/Sema/bool-compare.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: most lines check that clang
// warns (or not) when a boolean expression is compared with a constant,
// and two chained comparisons are expected errors. An ok_ test must check
// clean, so every boolean result is materialised as an i32 0/1 via the
// gt/lt/ge/le/eq/ne helpers (bool locals do not lower, and a bool cannot
// be compared with an i32, E300/E505), which is the well-formed form of
// the C expressions; the chained comparisons are written with explicit
// parentheses. The warned/no-warning distinction has no SafeC equivalent
// and is dropped. main added (C has none).
fn gt(a: i32, b: i32) -> i32 { if (a > b) { return 1; } return 0; }
fn lt(a: i32, b: i32) -> i32 { if (a < b) { return 1; } return 0; }
fn ge(a: i32, b: i32) -> i32 { if (a >= b) { return 1; } return 0; }
fn le(a: i32, b: i32) -> i32 { if (a <= b) { return 1; } return 0; }
fn eq(a: i32, b: i32) -> i32 { if (a == b) { return 1; } return 0; }
fn ne(a: i32, b: i32) -> i32 { if (a != b) { return 1; } return 0; }
fn or1(a: i32, b: i32) -> i32 { if (a != 0) { return 1; } if (b != 0) { return 1; } return 0; }
fn and1(a: i32, b: i32) -> i32 { if (a == 0) { return 0; } if (b == 0) { return 0; } return 1; }
fn not1(a: i32) -> i32 { if (a == 0) { return 1; } return 0; }
fn f(x: i32, y: i32, z: i32) -> i32 {
    var a: i32 = x;
    var b: i32 = y;
    var s: i32 = 0;
    var t: i32 = 0;
    t = gt(a, 2);
    if (gt(t, 1) != 0) { s += 1; }
    if (gt(a, b) != 0) { s += 1; }
    if (lt(a, b) != 0) { s += 1; }
    if (ge(a, b) != 0) { s += 1; }
    if (le(a, b) != 0) { s += 1; }
    if (eq(a, b) != 0) { s += 1; }
    if (ne(a, b) != 0) { s += 1; }
    if (gt(a, 0) != 0) { s += 1; }
    if (gt(a, 1) != 0) { s += 1; }
    if (gt(a, 2) != 0) { s += 1; }
    if (ge(a, -1) != 0) { s += 1; }
    if (le(a, -1) != 0) { s += 1; }
    t = gt(not1(a), 0);
    if (t != 0) { s += 1; }
    t = gt(not1(a), 1);
    if (t != 0) { s += 1; }
    t = gt(not1(a), 2);
    if (t != 0) { s += 1; }
    t = gt(not1(a), -1);
    if (t != 0) { s += 1; }
    t = lt(not1(a), 0);
    if (t != 0) { s += 1; }
    t = lt(not1(a), 1);
    if (t != 0) { s += 1; }
    t = ge(not1(a), 0);
    if (t != 0) { s += 1; }
    t = ge(not1(a), 1);
    if (t != 0) { s += 1; }
    t = le(not1(a), 1);
    if (t != 0) { s += 1; }
    t = gt(or1(a, b), 1);
    if (t != 0) { s += 1; }
    t = gt(and1(a, b), 0);
    if (t != 0) { s += 1; }
    t = lt(a, y);
    if (gt(t, 1) != 0) { s += 1; }
    t = lt(a, y);
    if (eq(t, 2) != 0) { s += 1; }
    t = lt(a, y);
    if (eq(t, -1) != 0) { s += 1; }
    t = lt(a, y);
    if (ne(t, 2) != 0) { s += 1; }
    if (gt(lt(a, y), z) != 0) { s += 1; }
    if (gt(lt(a, y), lt(z, y)) != 0) { s += 1; }
    if (eq(lt(a, y), lt(z, y)) != 0) { s += 1; }
    if (ne(lt(a, y), lt(z, y)) != 0) { s += 1; }
    if (lt(eq(z, x), eq(y, z)) != 0) { s += 1; }
    if (ne(lt(a, y), lt(eq(z, x), eq(y, z))) != 0) { s += 1; }
    t = not1(a);
    if (gt(0, t) != 0) { s += 1; }
    t = not1(a);
    if (gt(2, t) != 0) { s += 1; }
    t = not1(a);
    if (gt(y, t) != 0) { s += 1; }
    t = or1(a, b);
    if (eq(t, 1) != 0) { s += 1; }
    t = lt(a, y);
    if (eq(z, t) != 0) { s += 1; }
    t = lt(a, y);
    if (ne(t, -1) != 0) { s += 1; }
    if (gt(lt(z, y), lt(a, y)) != 0) { s += 1; }
    if (eq(lt(z, y), lt(a, y)) != 0) { s += 1; }
    if (ne(lt(z, y), lt(a, y)) != 0) { s += 1; }
    if (lt(eq(y, z), eq(z, x)) != 0) { s += 1; }
    if (ne(lt(eq(z, x), eq(y, z)), lt(a, y)) != 0) { s += 1; }
    if (ne(lt(eq(z, x), lt(-1, z)), lt(a, y)) != 0) { s += 1; }
    if (ne(lt(eq(z, x), 2), lt(a, y)) != 0) { s += 1; }
    return s;
}
fn main() -> i32 {
    var r: i32 = f(3, 1, 2);
    if (r < 0) { return 1; }
    return 0;
}
