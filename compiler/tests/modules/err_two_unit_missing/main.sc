// expect: E200 line 3
use d = include(dep.sc);
fn f() -> i32 { return d.Missing; }
