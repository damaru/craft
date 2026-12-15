// expect: E600 line 7
// A mutually recursive pair of `comptime fn`s that never terminates is stopped by
// the call-depth limit, not by the const cycle detector: the values are
// being computed, not re-entered through a constant (that is
// `err_cycle_const.sc`)
comptime fn a(n: i32) -> i32 { return b(n); }
comptime fn b(n: i32) -> i32 { return a(n); }
const X: i32 = a(1);
