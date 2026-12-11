// dump: hir
// q: Q140
// A comparison on a satisfying type is the borrowed-operand requirement call
// `PartialEq.equals` / `PartialOrd.lt`. A non-place operand is first held in
// a statement-scope temporary (`temp stmt ...`).
struct Point { x: i32, y: i32 }

satisfy PartialEq(Point) { }
satisfy PartialOrd(Point) { }

fn mk() -> Point { return Point { x: 1, y: 2 }; }

fn f(p: Point) -> bool {
    const a: bool = p == mk();
    const b: bool = p < mk();
    const c: bool = p != mk();
    return a && b && c;
}
