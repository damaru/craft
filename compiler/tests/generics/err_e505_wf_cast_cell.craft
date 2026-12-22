// expect: E505 line 12
// q: Q156
// A cast target is a written type expression checked after substitution
// (Requirement 15): the pointer target `[]Cell(N)` in a cast is E505 where
// `N` is not `Copy`.
struct N { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

fn main() -> i32 {
    var x: i32 = 0;
    var p = &x as ptr []Cell(N);
    return 0;
}
