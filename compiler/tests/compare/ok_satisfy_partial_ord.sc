// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
satisfy PartialEq(Point) { }
satisfy PartialOrd(Point) { }
fn lt(a: Point, b: Point) -> bool { return a < b; }
fn gt(a: Point, b: Point) -> bool { return a > b; }
fn le(a: Point, b: Point) -> bool { return a <= b; }
fn ge(a: Point, b: Point) -> bool { return a >= b; }
