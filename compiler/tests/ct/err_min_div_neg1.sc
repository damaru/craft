// expect: E300 line 5
// MIN / -1 overflows the type.  The checker's constant arithmetic catches
// it (E300) before the interpreter could trap, so the code is E300 rather
// than an E601 from `arith.c`.  `%` has the same rule.
const Q: i32 = (-2147483648) / (-1);
