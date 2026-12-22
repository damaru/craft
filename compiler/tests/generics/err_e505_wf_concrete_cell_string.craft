// expect: E505 line 11
// q: Q156
// `Cell(T)` requires `Copy(T)`: a concrete argument that is not `Copy`
// (`String`, which holds an exclusive `mut` view) is E505 at the type
// expression, naming `Cell`'s declaration `where`.  The private `Box` reports
// it exactly once (its fields are checked in one pass only).
struct String { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

struct Box { c: Cell(String) }

fn main() -> i32 {
    return 0;
}
