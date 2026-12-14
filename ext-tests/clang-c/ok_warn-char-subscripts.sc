// source: refs/rust/src/llvm-project/clang/test/Sema/warn-char-subscripts.c
// tags: sema
// review: ok
// c-note: upstream is -verify (-Wchar-subscripts): t1-t10, t12, t13
// expect a warning when the subscript (either operand order, or a
// char* base) has type plain char / typedef-char, and none for
// signed/unsigned char or their typedefs; t11 (char literal 'a',
// known positive) does not warn, t12/t13 (char variables, even with
// known value 'a') do, t14 (const char -1) warns on type and on the
// -1 bound. SafeC has no plain-char subscript to diagnose (x as
// c_char emits an undefined helper and subscript types must match
// the index type), so each case is (tag, value) data: tag 1 = plain
// char, 2 = signed char, 3 = unsigned char, 4 = char literal; the
// warning rule encoded in warns() is tag==1 (any value), plus a
// bound warning when the value is negative. t1..t14 keep their
// shape and return their warning count (t14 returns 2); both operand
// orders and the pointer-base cases (t3-t5) collapse to the same
// tag check since the subscript type is what matters. returnsChar
// becomes a plain function returning the tag. The int array reads
// use an i32 zero index (a c_char index does not lower). main is
// added (upstream has none).
fn warns(tag: i32, val: i32) -> i32 {
    var n: i32 = 0;
    if (tag == 1) { n += 1; }
    if (val < 0) { n += 1; }
    return n;
}

fn returns_char_tag() -> i32 {
    return 1;
}

fn t1() -> i32 {
    var array: [1]i32 = [0];
    var subscript: c_char = 0;
    var val: i32 = array[0] + subscript as i32;
    if (val != 0) { return 99; }
    return warns(1, 0);
}

fn t2() -> i32 {
    var array: [1]i32 = [0];
    var subscript: c_char = 0;
    var val: i32 = array[0] + subscript as i32;
    if (val != 0) { return 99; }
    return warns(1, 0);
}

fn t3() -> i32 {
    var subscript: c_char = 0;
    return warns(1, subscript as i32);
}

fn t4() -> i32 {
    var subscript: c_char = 0;
    return warns(1, subscript as i32);
}

fn t5() -> i32 {
    return warns(returns_char_tag(), 0);
}

fn t6() -> i32 {
    var subscript: c_schar = 0;
    return warns(2, subscript as i32);
}

fn t7() -> i32 {
    var subscript: c_uchar = 0;
    return warns(3, subscript as i32);
}

fn t8() -> i32 {
    var subscript: c_char = 0;
    return warns(1, subscript as i32);
}

fn t9() -> i32 {
    var subscript: c_schar = 0;
    return warns(2, subscript as i32);
}

fn t10() -> i32 {
    var subscript: c_uchar = 0;
    return warns(3, subscript as i32);
}

fn t11() -> i32 {
    var array: [256]i32 = [0, ..];
    var val: i32 = array[97];
    if (val != 0) { return 99; }
    return warns(4, 97);
}

fn t12() -> i32 {
    var array: [256]i32 = [0, ..];
    var b: c_char = 97;
    var val: i32 = array[97] + b as i32;
    if (val != 97) { return 99; }
    return warns(1, 97);
}

fn t13() -> i32 {
    var array: [256]i32 = [0, ..];
    var b: c_char = 97;
    var val: i32 = array[97] + b as i32;
    if (val != 97) { return 99; }
    return warns(1, 97);
}

fn t14() -> i32 {
    var array: [256]i32 = [0, ..];
    var b: c_char = 0 - 1;
    var val: i32 = array[0] + b as i32;
    if (val != 0 - 1) { return 99; }
    return warns(1, 0 - 1);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (t1() != 1) { bad += 1; }
    if (t2() != 1) { bad += 1; }
    if (t3() != 1) { bad += 1; }
    if (t4() != 1) { bad += 1; }
    if (t5() != 1) { bad += 1; }
    if (t6() != 0) { bad += 1; }
    if (t7() != 0) { bad += 1; }
    if (t8() != 1) { bad += 1; }
    if (t9() != 0) { bad += 1; }
    if (t10() != 0) { bad += 1; }
    if (t11() != 0) { bad += 1; }
    if (t12() != 1) { bad += 1; }
    if (t13() != 1) { bad += 1; }
    if (t14() != 2) { bad += 1; }
    return bad;
}
