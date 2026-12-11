// dump: hir
// q: Q140
struct Point { x: i32, y: i32 }
satisfy PartialEq(Point) { }
satisfy PartialOrd(Point) { }
fn cmp(r: ref(_, Point), b: Point) -> bool { return r < b; }
