// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
satisfy PartialEq(Point) { }
satisfy PartialOrd(Point) { }
fn mk(n: i32) -> Point { return Point { x: n, y: n }; }
fn cmp(a: Point) -> bool { return mk(1) < a; }
