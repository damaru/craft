// dump: hir
// q: Q140
enum Color { Red, Green }
fn ints(a: i32, b: i32) -> bool { return a == b && a < b && a <= b && a > b && a >= b; }
fn floats(a: f32, b: f32) -> bool { return a == b && a < b && a <= b && a > b && a >= b; }
fn chars(a: char, b: char) -> bool { return a == b && a < b && a <= b && a > b && a >= b; }
fn bools(a: bool, b: bool) -> bool { return a == b; }
fn ptrs(a: ptr i32, b: ptr i32) -> bool { return a == b && a < b && a <= b && a > b && a >= b; }
fn enums(a: Color, b: Color) -> bool { return a == b; }
fn fns(a: (i32) -> i32, b: (i32) -> i32) -> bool { return a == b; }
