// expect: E601 line 10
// A variant pattern that does not match the value is reported (HP_VARIANT).
enum E {
    A,
    B(i32),
    C
}

comptime fn only_a(x: E) -> i32 {
    var E.A = x;
    return 1;
}

const V: i32 = only_a(E.C);
