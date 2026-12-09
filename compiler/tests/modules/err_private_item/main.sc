// expect: E204 line 3
use d = include("dep.sc");
fn f() -> i32 { return d.B; }
