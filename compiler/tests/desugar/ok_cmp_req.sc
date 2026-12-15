// dump: hir
// q: Q140
// A comparison on a satisfying type is the borrowed-operand requirement call
// `PartialEq.equals` / `PartialOrd.lt`. A non-place operand is first held in
// a statement-scope temporary (`temp stmt ...`).
struct Point { x: i32, y: i32 }

fn point_eq(a: ref(Point), b: ref(Point)) -> bool { return a.x == b.x; }
fn point_lt(a: ref(Point), b: ref(Point)) -> bool { return a.x < b.x; }
fn point_le(a: ref(Point), b: ref(Point)) -> bool { return a.x <= b.x; }
satisfy PartialEq(Point) { const equals = point_eq; }
satisfy PartialOrd(Point) { const lt = point_lt; const le = point_le; }

fn mk() -> Point { return Point { x: 1, y: 2 }; }

fn f(p: Point) -> bool {
    const a: bool = p == mk();
    const b: bool = p < mk();
    const c: bool = p != mk();
    return a && b && c;
}
