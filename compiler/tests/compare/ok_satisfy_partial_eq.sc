// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
satisfy PartialEq(Point) { }
fn eq(a: Point, b: Point) -> bool { return a == b; }
fn ne(a: Point, b: Point) -> bool { return a != b; }
