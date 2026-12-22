// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
fn point_eq(a: ref(Point), b: ref(Point)) -> bool { return a.x == b.x; }
fn point_lt(a: ref(Point), b: ref(Point)) -> bool { return a.x < b.x; }
fn point_le(a: ref(Point), b: ref(Point)) -> bool { return a.x <= b.x; }
satisfy PartialEq(Point) { const equals = point_eq; }
satisfy PartialOrd(Point) { const lt = point_lt; const le = point_le; }
fn lt(a: Point, b: Point) -> bool { return a < b; }
fn gt(a: Point, b: Point) -> bool { return a > b; }
fn le(a: Point, b: Point) -> bool { return a <= b; }
fn ge(a: Point, b: Point) -> bool { return a >= b; }
