// source: refs/rust/src/llvm-project/clang/test/Sema/warn-logical-not-compare.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Wlogical-not-parentheses: `!lhs OP rhs`
// for OP in == != < > <= >= warns (not parenthesised), while no-`!`,
// `(!lhs) OP rhs` and `!(lhs OP rhs)` forms do not; an enum variant
// and a macro-expanded `X(!x == 1 && 1)` (PR16673, warns but with no
// usable fix-it) are included, and `!!a == !!b` on pointers is silent.
// SafeC has no warnings; local/global ptr and most derefs do not
// lower (pointer case becomes an i32 nonzero flag), the bool results are
// kept as i32 0/1 (`!x` spelled as `x == 0` via a typed local; bool
// locals do lower since 9e6464c), enum fields/params keep the enum, and
// assigning to a param is not allowed so values flow through
// locals/returns. Each
// form is a helper: cmp_op/lnot_cmp compute the C meaning, warns()
// is the rule (warn iff bare `!` on the LHS of a comparison, no
// parens, exactly one `!` - `!!` is parenthesised-by-second-`!` and
// silent, macro case warns with fixit=0), parenthesised forms pass
// paren=1. test1/test2/PR16673 keep their C sequence of assignments
// and return the warning count: test1 warns 7 (6 ops + getInt()),
// test2 warns 4 (e/e1 combos), PR16673 warns 1. cmp_pointers is the
// `!!a == !!b` case over i32 flags. main is added (upstream none).
enum E { e1, e2 }
fn get_int() -> i32 { return 3; }
fn get_e() -> i32 { return 1; }
fn is_zero(x: i32) -> i32 {
    if (x == 0) { return 1; }
    return 0;
}
fn cmp_op(op: i32, a: i32, b: i32) -> i32 {
    if (op == 0) { if (a == b) { return 1; } return 0; }
    if (op == 1) { if (a != b) { return 1; } return 0; }
    if (op == 2) { if (a < b) { return 1; } return 0; }
    if (op == 3) { if (a > b) { return 1; } return 0; }
    if (op == 4) { if (a <= b) { return 1; } return 0; }
    if (a >= b) { return 1; }
    return 0;
}
fn warns(nots: i32, paren: i32, is_cmp: i32) -> i32 {
    if (is_cmp == 0) { return 0; }
    if (paren == 1) { return 0; }
    if (nots == 1) { return 1; }
    return 0;
}
fn bare_not(i1v: i32, i2v: i32, op: i32) -> i32 {
    var ln: i32 = is_zero(i1v);
    var r: i32 = cmp_op(op, ln, i2v);
    return r + warns(1, 0, 1) * 100;
}
fn paren_not(i1v: i32, i2v: i32, op: i32) -> i32 {
    var ln: i32 = is_zero(i1v);
    var r: i32 = cmp_op(op, ln, i2v);
    return r + warns(1, 1, 1) * 100;
}
fn plain_cmp(i1v: i32, i2v: i32, op: i32) -> i32 {
    var r: i32 = cmp_op(op, i1v, i2v);
    return r + warns(0, 0, 1) * 100;
}
fn not_cmp(i1v: i32, i2v: i32, op: i32) -> i32 {
    var r: i32 = cmp_op(op, i1v, i2v);
    var n: i32 = is_zero(r);
    return n + warns(1, 1, 1) * 100;
}
fn test1(i1: i32, i2: i32) -> i32 {
    var ret: i32 = 0;
    var w: i32 = 0;
    var v: i32 = bare_not(i1, i2, 0); ret = v % 100; w += v / 100;
    v = bare_not(i1, i2, 1); ret = v % 100; w += v / 100;
    v = bare_not(i1, i2, 2); ret = v % 100; w += v / 100;
    v = bare_not(i1, i2, 3); ret = v % 100; w += v / 100;
    v = bare_not(i1, i2, 4); ret = v % 100; w += v / 100;
    v = bare_not(i1, i2, 5); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 0); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 1); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 2); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 3); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 4); ret = v % 100; w += v / 100;
    v = plain_cmp(i1, i2, 5); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 0); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 1); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 2); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 3); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 4); ret = v % 100; w += v / 100;
    v = paren_not(i1, i2, 5); ret = v % 100; w += v / 100;
    v = bare_not(get_int(), i1, 0); ret = v % 100; w += v / 100;
    v = paren_not(get_int(), i1, 0); ret = v % 100; w += v / 100;
    if (ret == 999) { w += 1; }
    return w;
}
fn test2(ev: i32) -> i32 {
    var ret: i32 = 0;
    var w: i32 = 0;
    var e1v: i32 = 0;
    var v: i32 = plain_cmp(ev, e1v, 0); ret = v % 100; w += v / 100;
    v = plain_cmp(ev, get_e(), 0); ret = v % 100; w += v / 100;
    v = plain_cmp(get_e(), e1v, 0); ret = v % 100; w += v / 100;
    v = plain_cmp(get_e(), get_e(), 0); ret = v % 100; w += v / 100;
    v = bare_not(ev, e1v, 0); ret = v % 100; w += v / 100;
    v = bare_not(ev, get_e(), 0); ret = v % 100; w += v / 100;
    v = bare_not(get_e(), e1v, 0); ret = v % 100; w += v / 100;
    v = bare_not(get_e(), get_e(), 0); ret = v % 100; w += v / 100;
    v = not_cmp(ev, e1v, 0); ret = v % 100; w += v / 100;
    v = not_cmp(ev, get_e(), 0); ret = v % 100; w += v / 100;
    v = not_cmp(get_e(), e1v, 0); ret = v % 100; w += v / 100;
    v = not_cmp(get_e(), get_e(), 0); ret = v % 100; w += v / 100;
    v = paren_not(ev, e1v, 0); ret = v % 100; w += v / 100;
    v = paren_not(ev, get_e(), 0); ret = v % 100; w += v / 100;
    v = paren_not(get_e(), e1v, 0); ret = v % 100; w += v / 100;
    v = paren_not(get_e(), get_e(), 0); ret = v % 100; w += v / 100;
    if (ret == 999) { w += 1; }
    return w;
}
fn pr16673(x: i32) -> i32 {
    var ln: i32 = is_zero(x);
    var c: i32 = cmp_op(0, ln, 1);
    var ret: i32 = c;
    var w: i32 = warns(1, 0, 1);
    if (ret == 999) { w += 1; }
    return w;
}
fn cmp_pointers(av: i32, bv: i32) -> i32 {
    var na: i32 = av;
    if (na == 0) { na = 0; } else { na = 1; }
    var nb: i32 = bv;
    if (nb == 0) { nb = 0; } else { nb = 1; }
    var r: i32 = 0;
    if (na == nb) { r = 1; }
    return r + warns(2, 0, 1) * 100;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(5, 5) != 7) { bad += 1; }
    if (test1(0, 0) != 7) { bad += 1; }
    if (test2(1) != 4) { bad += 1; }
    if (test2(0) != 4) { bad += 1; }
    if (pr16673(5) != 1) { bad += 1; }
    var v: i32 = cmp_pointers(7, 9);
    if (v % 100 != 1) { bad += 1; }
    if (v / 100 != 0) { bad += 1; }
    var e: E = E.e2;
    if (e == E.e1) { bad += 1; }
    return bad;
}
