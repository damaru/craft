// expect: E603 line 4
// Q119: a float constant reaching the interpreter is E603, here in the
// condition of a `when`.
when (1.5 > 0.0) {
    const A: i32 = 1;
}
