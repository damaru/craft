// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
fn point_eq(a: ref(Point), b: ref(Point)) -> bool { return a.x == b.x; }
satisfy PartialEq(Point) { const equals = point_eq; }
fn eq(a: Point, b: Point) -> bool { return a == b; }
fn ne(a: Point, b: Point) -> bool { return a != b; }
