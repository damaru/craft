// expect: E505 line 13
// q: Q156
// An explicit generic argument is a written type expression checked after
// substitution (Requirement 15): `Cell(N)` written as the type argument of
// `count` is E505 where `N` is not `Copy`.
struct N { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

fn count(T: type) -> i32 { return 0; }

fn main() -> i32 {
    return count(Cell(N));
}
