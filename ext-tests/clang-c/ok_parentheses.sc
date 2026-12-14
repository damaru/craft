// source: refs/rust/src/llvm-project/clang/test/Sema/parentheses.c
// tags: sema
// review: ok
// c-note: upstream is -Wparentheses tests: assignment-as-condition, & vs ==/<
// precedence warnings, and ?: vs arithmetic/bitwise precedence warnings, each
// with fix-it notes. SafeC parses & tighter than == and has no ?: (it is an
// if-expression), so the ok_ form keeps the fully parenthesised, warning-free
// spellings the C file shows as the accepted counterparts, plus the eagerly
// evaluated logical forms. Void casts become assignments to sinks / if
// conditions; _Bool b becomes i32 0/1 (bool locals do not lower) and
// someConditionFunc() (an _Bool return) becomes cond_fn() -> i32; void* p
// becomes an i32 descriptor (ptr params do not lower). Every conditional_op
// expression is evaluated as an if-expression assigning 1 or 2 to a sink, so
// the precedence the C caret points at is the grouping written here. The
// assignment-as-condition forms are sequenced as plain assignments then the
// test (assignment is a statement, not an expression, E107). main is
// added (C has none) and drives if_assign/bitwise_rel/conditional_op.
fn cond_fn() -> i32 { return 1; }
fn if_assign() -> i32 {
    var i: i32 = 0;
    var bad: i32 = 0;
    i = 4;
    if (i != 0) { bad += 0; }
    if (i != 4) { bad += 1; }
    i = 4;
    if (i == 4) { bad += 0; }
    if (i != 4) { bad += 1; }
    return bad;
}
fn bitwise_rel(i: c_uint) -> i32 {
    var bad: i32 = 0;
    var s: i32 = 0;
    var n2: i32 = 2;
    var n0: i32 = 0;
    var n255: i32 = 255;
    var n30: i32 = 30;
    var n1: i32 = 1;
    var n3: i32 = 3;
    var c2: c_uint = n2 as c_uint;
    var c0: c_uint = n0 as c_uint;
    var c255: c_uint = n255 as c_uint;
    var c30: c_uint = n30 as c_uint;
    var c1: c_uint = n1 as c_uint;
    var c3: c_uint = n3 as c_uint;
    var a1: i32 = if ((i & c2) == c0) { 1 } else { 0 };
    s += a1;
    var a2: i32 = if (c0 == (i & c2)) { 1 } else { 0 };
    s += a2;
    var a3: i32 = if ((i & c255) < c30) { 1 } else { 0 };
    s += a3;
    if (((i & c2) == c0) != (a1 == 1)) { bad += 1; }
    var sel: c_uint = if (c2 == c0) { c1 } else { c0 };
    if ((i & sel) != c0) { bad += 1; }
    var e1v: i32 = if (i == c1) { 1 } else { 0 };
    var e1w: i32 = if (i == c2) { 1 } else { 0 };
    var e1x: i32 = if (i == c3) { 1 } else { 0 };
    var e1: i32 = if ((e1v | e1w | e1x) != 0) { 1 } else { 0 };
    s += e1;
    var e2v: i32 = if (i != c1) { 1 } else { 0 };
    var e2w: i32 = if (i != c2) { 1 } else { 0 };
    var e2x: i32 = if (i != c3) { 1 } else { 0 };
    var e2: i32 = if ((e2v & e2w & e2x) != 0) { 1 } else { 0 };
    s += e2;
    if (s < 0) { bad += 1; }
    return bad;
}
fn conditional_op(x: i32, y: i32, b: i32, p: i32) -> i32 {
    var bad: i32 = 0;
    var s: i32 = 0;
    var t01: i32 = if ((x + cond_fn()) != 0) { 1 } else { 2 };
    s += t01;
    var t02: i32 = if ((x + cond_fn()) != 0) { 1 } else { 2 };
    s += t02;
    var t03: i32 = if ((x - b) != 0) { 1 } else { 2 };
    s += t03;
    var eqv: i32 = if (x == y) { 1 } else { 0 };
    var t04: i32 = if ((x * eqv) != 0) { 1 } else { 2 };
    s += t04;
    var dv: i32 = if (x == 0) { 1 } else { 0 };
    dv += 1;
    var t05: i32 = if ((x / dv) != 0) { 1 } else { 2 };
    var t06: i32 = if ((x % 2) != 0) { 1 } else { 2 };
    s += t06;
    var t07: i32 = if ((x + p) != 0) { 1 } else { 2 };
    s += t07;
    var t08: i32 = if ((p + x) != 0) { 1 } else { 2 };
    s += t08;
    var t09: i32 = if ((p + b) != 0) { 1 } else { 2 };
    s += t09;
    var t10: i32 = if ((x + y) > 0) { 1 } else { 2 };
    s += t10;
    var yv: i32 = if (y > 0) { 1 } else { 0 };
    var t11: i32 = if ((x + yv) != 0) { 1 } else { 2 };
    s += t11;
    var bv: i32 = if (b != 0) { 5 } else { 2 };
    var t12a: i32 = 16 | bv;
    var t12: i32 = if (b != 0) { 240 } else { t12a };
    s += t12;
    var p1: i32 = if (b != 0) { 240 } else { 16 };
    var p2: i32 = if (b != 0) { 5 } else { 2 };
    var t13: i32 = p1 | p2;
    s += t13;
    var t14a: i32 = if ((16 | b) != 0) { 5 } else { 2 };
    var t14: i32 = if (b != 0) { 240 } else { t14a };
    s += t14;
    var t15: i32 = if ((x | b) != 0) { 1 } else { 2 };
    s += t15;
    var t16: i32 = if ((x & b) != 0) { 1 } else { 2 };
    s += t16;
    var t17: i32 = if ((x | b) != 0) { 1 } else { 2 };
    s += t17;
    var bv2: i32 = if (b != 0) { 1 } else { 2 };
    var t18: i32 = if ((x | bv2) != 0) { 1 } else { 0 };
    s += t18;
    var t19: i32 = if ((x & b) != 0) { 1 } else { 2 };
    s += t19;
    var t20: i32 = if ((x & bv2) != 0) { 1 } else { 0 };
    s += t20;
    var t21: i32 = if ((x ^ b) != 0) { 1 } else { 2 };
    s += t21;
    var t22: i32 = if ((x != 0) || (b != 0)) { 1 } else { 2 };
    s += t22;
    var t23: i32 = if ((x != 0) && (b != 0)) { 1 } else { 2 };
    s += t23;
    if (s < 0) { bad += 1; }
    if (t06 != 1 && t06 != 2) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += if_assign();
    var n6: i32 = 6;
    var u: c_uint = n6 as c_uint;
    bad += bitwise_rel(u);
    bad += conditional_op(3, 3, 1, 0);
    bad += conditional_op(0, 1, 0, 5);
    return bad;
}
