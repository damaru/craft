// expect: E112 line 3
// A macro may not return prop: the diagnostic names theorem (ISS-217).
macro f(x: i32) -> prop { return x; }
