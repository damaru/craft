// expect: E300 line 4 col 16
// A const initializer typed outside sema_check_unit's order must still meet
// its declared type, even though nothing in the unit forces the check early.
const N: i32 = true;
fn f() -> i32 { return N; }
