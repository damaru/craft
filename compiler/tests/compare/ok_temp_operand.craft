// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
fn point_eq(a: ref(Point), b: ref(Point)) -> bool { return a.x == b.x; }
fn point_lt(a: ref(Point), b: ref(Point)) -> bool { return a.x < b.x; }
fn point_le(a: ref(Point), b: ref(Point)) -> bool { return a.x <= b.x; }
satisfy PartialEq(Point) { const equals = point_eq; }
satisfy PartialOrd(Point) { const lt = point_lt; const le = point_le; }
fn mk(n: i32) -> Point { return Point { x: n, y: n }; }
fn cmp(a: Point) -> bool { return mk(1) < a; }
