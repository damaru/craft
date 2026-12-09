// expect: E201 line 3
const a: i32 = 1;
fn f() -> i32 { const a: i32 = 2; return a; }
