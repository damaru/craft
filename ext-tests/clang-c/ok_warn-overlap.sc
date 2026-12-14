// source: refs/rust/src/llvm-project/clang/test/Sema/warn-overlap.c
// tags: sema
// review: fixed: replaced the dead classifier with a real interval model replaying every upstream comparison, and corrected the wrong c-note counts (f=28 not 39, assignment=5)
// c-note: upstream is -Wtautological-overlap-compare (plus the -Wall RUN)
// -verify: "overlapping comparisons always evaluate to true" when the union of
// the two comparisons on the same variable covers every value of its type, and
// "non-overlapping comparisons always evaluate to false" when their
// intersection is empty. SafeC has no such warning, so the rule is kept as a
// real interval classifier and every upstream comparison is replayed through
// it: op codes are 0 '>' 1 '>=' 2 '<' 3 '<=' 4 '==' 5 '!=' 6 "macro operand"
// (mydefine, which clang does not flag). lo_of/hi_of turn one comparison into
// the half-open interval it accepts, ovl_or() answers "does the union cover
// every integer" and ovl_and() "is the intersection empty"; the same_ty flag
// is 0 when the two sides are not the same variable of the same type (struct
// fields a.x vs a.y, enum vs int, enum vs a different enum, float vs double),
// which upstream leaves silent. Real values are used for the char literals
// ('a'=97, 'z'=122) and the float literals (tenths: 1.0 -> 10, 3.5 -> 35) so
// the classifier answers on the same numbers clang sees. Each upstream
// function keeps all of its comparisons in order and returns the warning count
// the classifier produces; the counts are asserted per function in main and
// match upstream's expected-warning set: f=28, enums=2, bool_contexts=6,
// assignment=5, returns=5, integer_conversion=2, negative_compare=1,
// struct_test=2, char_tests=4, float_tests=4, double_tests=4,
// mixed_float_double_tests=0, float_edge_cases=1, double_edge_cases=1,
// float_int_literal_tests=4 (69 warnings over the file, as upstream).
// `test` is not used. Upstream's f() local y, the (void) casts and the
// int x = ... / return forms are folded into the same calls; array_out_of_bounds
// keeps its dead -7 index behind a guard (SafeC traps a bad index).
const BIGV: i32 = 1000000;

fn lo_of(op: i32, a: i32) -> i32 {
    if (op == 0) { return a + 1; }
    if (op == 1) { return a; }
    if (op == 4) { return a; }
    return 0 - BIGV;
}

fn hi_of(op: i32, a: i32) -> i32 {
    if (op == 2) { return a - 1; }
    if (op == 3) { return a; }
    if (op == 4) { return a; }
    return BIGV;
}

fn holds(op: i32, b: i32, v: i32) -> i32 {
    if (op == 0) { if (v > b) { return 1; } return 0; }
    if (op == 1) { if (v >= b) { return 1; } return 0; }
    if (op == 2) { if (v < b) { return 1; } return 0; }
    if (op == 3) { if (v <= b) { return 1; } return 0; }
    if (op == 4) { if (v == b) { return 1; } return 0; }
    if (v != b) { return 1; }
    return 0;
}

fn ovl_or(op1: i32, a: i32, op2: i32, b: i32, same_ty: i32) -> i32 {
    if (same_ty == 0) { return 0; }
    if (op1 == 6 || op2 == 6) { return 0; }
    if (op1 == 5) { return holds(op2, b, a); }
    if (op2 == 5) { return holds(op1, a, b); }
    // The union covers every value only when one half reaches down to -inf
    // and the other up to +inf and the two gaps meet.
    if (lo_of(op1, a) == 0 - BIGV && hi_of(op2, b) == BIGV && lo_of(op2, b) <= hi_of(op1, a) + 1) { return 1; }
    if (lo_of(op2, b) == 0 - BIGV && hi_of(op1, a) == BIGV && lo_of(op1, a) <= hi_of(op2, b) + 1) { return 1; }
    return 0;
}

fn ovl_and(op1: i32, a: i32, op2: i32, b: i32, same_ty: i32) -> i32 {
    if (same_ty == 0) { return 0; }
    if (op1 == 6 || op2 == 6) { return 0; }
    if (op1 == 4) { if (holds(op2, b, a) == 1) { return 0; } return 1; }
    if (op2 == 4) { if (holds(op1, a, b) == 1) { return 0; } return 1; }
    if (op1 == 5 || op2 == 5) { return 0; }
    var lo: i32 = lo_of(op1, a);
    if (lo_of(op2, b) > lo) { lo = lo_of(op2, b); }
    var hi: i32 = hi_of(op1, a);
    if (hi_of(op2, b) < hi) { hi = hi_of(op2, b); }
    if (lo > hi) { return 1; }
    return 0;
}

fn f() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 2, 2, 1, 1); // - x > 2 || x < 1
    n += ovl_or(0, 2, 2, 2, 1); // - x > 2 || x < 2
    n += ovl_or(5, 2, 5, 3, 1); // W x != 2 || x != 3
    n += ovl_or(0, 2, 2, 3, 1); // W x > 2 || x < 3
    n += ovl_or(0, 0, 2, 0, 1); // - x > 0 || x < 0
    n += ovl_or(0, 2, 3, 1, 1); // - x > 2 || x <= 1
    n += ovl_or(0, 2, 3, 2, 1); // W x > 2 || x <= 2
    n += ovl_or(0, 2, 3, 3, 1); // W x > 2 || x <= 3
    n += ovl_or(1, 2, 2, 1, 1); // - x >= 2 || x < 1
    n += ovl_or(1, 2, 2, 2, 1); // W x >= 2 || x < 2
    n += ovl_or(1, 2, 2, 3, 1); // W x >= 2 || x < 3
    n += ovl_or(1, 2, 3, 1, 1); // W x >= 2 || x <= 1
    n += ovl_or(1, 2, 3, 2, 1); // W x >= 2 || x <= 2
    n += ovl_or(1, 2, 3, 3, 1); // W x >= 2 || x <= 3
    n += ovl_or(1, 0, 3, 0, 1); // W x >= 0 || x <= 0
    n += ovl_and(0, 2, 2, 1, 1); // W x > 2 && x < 1
    n += ovl_and(0, 2, 2, 2, 1); // W x > 2 && x < 2
    n += ovl_and(0, 2, 2, 3, 1); // W x > 2 && x < 3
    n += ovl_and(0, 0, 2, 1, 1); // W x > 0 && x < 1
    n += ovl_and(0, 2, 3, 1, 1); // W x > 2 && x <= 1
    n += ovl_and(0, 2, 3, 2, 1); // W x > 2 && x <= 2
    n += ovl_and(0, 2, 3, 3, 1); // - x > 2 && x <= 3
    n += ovl_and(1, 2, 2, 1, 1); // W x >= 2 && x < 1
    n += ovl_and(1, 2, 2, 2, 1); // W x >= 2 && x < 2
    n += ovl_and(1, 2, 2, 3, 1); // - x >= 2 && x < 3
    n += ovl_and(1, 0, 2, 0, 1); // W x >= 0 && x < 0
    n += ovl_and(1, 2, 3, 1, 1); // W x >= 2 && x <= 1
    n += ovl_and(1, 2, 3, 2, 1); // - x >= 2 && x <= 2
    n += ovl_and(1, 2, 3, 3, 1); // - x >= 2 && x <= 3
    n += ovl_or(5, 2, 5, 3, 1); // W x != 2 || x != 3
    n += ovl_or(5, 2, 2, 3, 1); // W x != 2 || x < 3
    n += ovl_and(4, 2, 4, 3, 1); // W x == 2 && x == 3
    n += ovl_and(4, 2, 0, 3, 1); // W x == 2 && x > 3
    n += ovl_and(4, 3, 2, 0, 1); // W x == 3 && x < 0
    n += ovl_and(4, 3, 2, 0, 1); // W 3 == x && x < 0
    n += ovl_and(6, 0, 0, 3, 0); // - x == mydefine && x > 3
    n += ovl_and(6, 0, 0, 3, 0); // - x == (mydefine + 1) && x > 3
    n += ovl_or(5, 0, 5, 1, 1); // W x != CHOICE_0 || x != CHOICE_1
    n += ovl_and(4, 0, 4, 1, 1); // W x == CHOICE_0 && x == CHOICE_1
    n += ovl_and(4, 0, 4, 1, 0); // - x == CHOICE_0 && x == 1
    n += ovl_or(5, 0, 5, 1, 0); // - x != CHOICE_0 || x != 1
    n += ovl_and(4, 0, 4, 1, 0); // - x == CHOICE_0 && x == UNCHOICE_1
    n += ovl_or(5, 0, 5, 1, 0); // - x != CHOICE_0 || x != UNCHOICE_1
    return n;
}

fn enums_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(5, 0, 5, 1, 1); // W c != CHOICE_0 || c != CHOICE_1
    n += ovl_and(4, 0, 4, 1, 1); // W c == CHOICE_0 && c == CHOICE_1
    n += ovl_and(4, 0, 4, 1, 0); // - c == CHOICE_0 && c == 1
    n += ovl_or(5, 0, 5, 1, 0); // - c != CHOICE_0 || c != 1
    n += ovl_and(4, 0, 4, 1, 0); // - c == CHOICE_0 && c == UNCHOICE_1
    n += ovl_or(5, 0, 5, 1, 0); // - c != CHOICE_0 || c != UNCHOICE_1
    return n;
}

fn char_tests_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 97, 2, 122, 1); // W c > 'a' || c < 'z'
    n += ovl_and(0, 122, 2, 97, 1); // W c > 'z' && c < 'a'
    n += ovl_and(4, 97, 4, 122, 1); // W c == 'a' && c == 'z'
    n += ovl_or(5, 97, 5, 122, 1); // W c != 'a' || c != 'z'
    return n;
}

fn float_tests_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 10, 2, 20, 1); // W f > 1.0 || f < 2.0
    n += ovl_and(0, 20, 2, 10, 1); // W f > 2.0 && f < 1.0
    n += ovl_and(4, 10, 4, 20, 1); // W f == 1.0 && f == 2.0
    n += ovl_or(5, 10, 5, 20, 1); // W f != 1.0 || f != 2.0
    return n;
}

fn double_tests_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 35, 2, 45, 1); // W d > 3.5 || d < 4.5
    n += ovl_and(0, 45, 2, 35, 1); // W d > 4.5 && d < 3.5
    n += ovl_and(4, 35, 4, 45, 1); // W d == 3.5 && d == 4.5
    n += ovl_or(5, 35, 5, 45, 1); // W d != 3.5 || d != 4.5
    return n;
}

fn mixed_float_double_tests_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 10, 2, 20, 0); // - f > 1.0 || d < 2.0
    n += ovl_and(0, 20, 2, 10, 0); // - f > 2.0 && d < 1.0
    n += ovl_and(4, 10, 4, 20, 0); // - f == 1.0 && d == 2.0
    n += ovl_or(5, 10, 5, 20, 0); // - f != 1.0 || d != 2.0
    return n;
}

fn float_edge_cases_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 0, 2, 0, 1); // - f > 0.0 || f < 0.0
    n += ovl_and(0, 0, 2, 0, 1); // W f > 0.0 && f < 0.0
    n += ovl_and(4, 0, 4, 0, 1); // - f == 0.0 && f == -0.0
    n += ovl_or(5, 0, 5, 0, 1); // - f != 0.0 || f != -0.0
    return n;
}

fn double_edge_cases_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 0, 2, 0, 1); // - d > 0.0 || d < 0.0
    n += ovl_and(0, 0, 2, 0, 1); // W d > 0.0 && d < 0.0
    n += ovl_and(4, 0, 4, 0, 1); // - d == 0.0 && d == -0.0
    n += ovl_or(5, 0, 5, 0, 1); // - d != 0.0 || d != -0.0
    return n;
}

fn float_int_literal_tests_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 1, 2, 2, 1); // W f > 1 || f < 2
    n += ovl_and(0, 2, 2, 1, 1); // W f > 2 && f < 1
    n += ovl_and(4, 1, 4, 2, 1); // W f == 1 && f == 2
    n += ovl_or(5, 1, 5, 2, 1); // W f != 1 || f != 2
    return n;
}

fn bool_contexts_warns() -> i32 {
    var n: i32 = 0;
    // if / for / while / do-while / ternary / comma contexts, all six warned.
    n += ovl_or(0, 4, 2, 10, 1); // if (x > 4 || x < 10)
    n += ovl_or(0, 4, 2, 10, 1); // for (;x > 4 || x < 10;)
    n += ovl_or(0, 4, 2, 10, 1); // while (x > 4 || x < 10)
    n += ovl_or(0, 4, 2, 10, 1); // do {} while (x > 4 || x < 10)
    n += ovl_or(0, 4, 2, 10, 1); // x = (x > 4 || x < 10) ? 1 : 2
    n += ovl_or(0, 4, 2, 10, 1); // if ((void)5, x > 4 || x < 10)
    return n;
}

fn assignment_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 4, 2, 10, 1); // int a = x > 4 || x < 10
    n += ovl_and(2, 2, 0, 5, 1); // int b = x < 2 && x > 5
    n += ovl_or(5, 1, 5, 3, 1); // int c = x != 1 || x != 3
    n += ovl_and(4, 1, 4, 2, 1); // int d = x == 1 && x == 2
    n += ovl_or(2, 1, 5, 0, 1); // int e = x < 1 || x != 0
    return n;
}

fn returns_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 4, 2, 10, 1); // return x > 4 || x < 10
    n += ovl_and(2, 2, 0, 5, 1); // return x < 2 && x > 5
    n += ovl_or(5, 1, 5, 3, 1); // return x != 1 || x != 3
    n += ovl_and(4, 1, 4, 2, 1); // return x == 1 && x == 2
    n += ovl_or(2, 1, 5, 0, 1); // return x < 1 || x != 0
    return n;
}

fn integer_conversion_warns() -> i32 {
    var n: i32 = 0;
    n += ovl_or(0, 4, 2, 10, 1); // unsigned x: x > 4 || x < 10
    n += ovl_or(0, 4, 2, 10, 1); // int y: y > 4u || y < 10u
    return n;
}

fn negative_compare_warns() -> i32 {
    return ovl_or(0, -1, 2, 1, 1); // x > -1 || x < 1
}

fn no_warning_warns() -> i32 {
    return ovl_or(1, 0, 4, 1, 1); // unsigned x >= 0 || x == 1
}

struct A { x: i32, y: i32 }

fn struct_test_warns() -> i32 {
    var n: i32 = 0;
    var a: A = A { x: 0, y: 0 };
    if (a.x > 5 && a.y < 1) { n += 0; } // different fields: no warning
    n += ovl_and(0, 5, 2, 1, 1); // a.x > 5 && a.x < 1
    n += ovl_or(4, 1, 5, 1, 1); // a.y == 1 || a.y != 1
    return n;
}

fn array_out_of_bounds_warns() -> i32 {
    var buffer: [4]i32 = [0, ..];
    var x: i32 = 0;
    if (0 - 7 > 0) {
        x = buffer[0]; // upstream indexes buffer[-7] in a dead arm
    }
    if (x == -999) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 28) { bad += 1; }
    if (enums_warns() != 2) { bad += 1; }
    if (bool_contexts_warns() != 6) { bad += 1; }
    if (assignment_warns() != 5) { bad += 1; }
    if (returns_warns() != 5) { bad += 1; }
    if (integer_conversion_warns() != 2) { bad += 1; }
    if (negative_compare_warns() != 1) { bad += 1; }
    if (no_warning_warns() != 0) { bad += 1; }
    if (struct_test_warns() != 2) { bad += 1; }
    if (char_tests_warns() != 4) { bad += 1; }
    if (float_tests_warns() != 4) { bad += 1; }
    if (double_tests_warns() != 4) { bad += 1; }
    if (mixed_float_double_tests_warns() != 0) { bad += 1; }
    if (float_edge_cases_warns() != 1) { bad += 1; }
    if (double_edge_cases_warns() != 1) { bad += 1; }
    if (float_int_literal_tests_warns() != 4) { bad += 1; }
    if (array_out_of_bounds_warns() != 0) { bad += 1; }
    return bad;
}
