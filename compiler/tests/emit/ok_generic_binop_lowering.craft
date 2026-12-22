// q: Q99
// Binary operators on abstract type parameters lower through their
// requirement operations, so generic str equality, user PartialEq and
// arithmetic dispatch through the concrete satisfaction after monomorphisation.
struct P { x: i32 }

fn p_eq(a: ref(P), b: ref(P)) -> bool { return a.x == b.x; }
satisfy PartialEq(P) { const equals = p_eq; }

fn twice(T: type, x: T) -> T where Add(T) { return x + x; }
fn same(T: type, a: T, b: T) -> bool where PartialEq(T) { return a == b; }
fn diff(T: type, a: T, b: T) -> bool where PartialEq(T) { return a != b; }
fn less(T: type, a: T, b: T) -> bool where PartialOrd(T) { return a < b; }

fn main() -> i32 {
    if twice(3) != 6 { return 1; }
    if twice(1.5) != 3.0 { return 2; }
    if !same("safe", "safe") { return 3; }
    if same("safe", "other") { return 4; }
    if !diff("a", "b") { return 5; }
    if !less(1, 2) { return 6; }
    if !same(P { x: 1 }, P { x: 1 }) { return 7; }
    if same(P { x: 1 }, P { x: 2 }) { return 8; }
    return 0;
}
