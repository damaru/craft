// expect: E201 line 3
use d = include("dep.sc");
fn f() -> i32 { const d: i32 = 1; return d; }
