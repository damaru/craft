// expect: E204 line 5
// q: Q38 Q49
use d = include(dep.sc);

fn f() -> i32 { return d.make().secret; }
