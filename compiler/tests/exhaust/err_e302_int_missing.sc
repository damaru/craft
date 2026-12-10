// expect: E302 line 7 col 5
// q: Q121
// A literal does not exhaust i32.  The correct missing list is
// "i32 -2147483648..=-1, i32 1..=2147483647"; the compiler instead prints
// the whole type range (see ok_int_full_range.sc for the owned defect).
fn f(x: i32) -> i32 {
    match x {
        0 => { return 1; }
    };
    return 0;
}
