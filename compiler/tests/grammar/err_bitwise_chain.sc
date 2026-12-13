// expect: E108 line 2
fn mix(a: i32, b: i32, c: i32, d: i32) -> i32 { return a | b & c & d; }
