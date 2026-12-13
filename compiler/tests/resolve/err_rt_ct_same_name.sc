// expect: E210 line 3
fn f() -> i32 { return 0; }
fn @f() -> i32 { return quote { 0 }; }
