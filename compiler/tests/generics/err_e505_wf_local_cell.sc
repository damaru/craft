// expect: E505 line 11
// q: Q156
// A local annotation is a written type expression checked after substitution
// (Requirement 15): `Cell(N)` where `N` is not `Copy` is E505 at the
// annotation, just as it is in a field or a signature.
struct N { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

fn main() -> i32 {
    var x: []Cell(N);
    return 0;
}
