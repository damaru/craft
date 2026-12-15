// q: Q119
// expect: E603 line 6
// Q119: a float in compile-time code is E603.  `1.0 / 2.0` is not a
// compile-time operation, and the interpreter reports the operand that
// makes the expression a float expression.
comptime fn halve() -> f64 { return 1.0 / 2.0; }
const H: f64 = halve();
