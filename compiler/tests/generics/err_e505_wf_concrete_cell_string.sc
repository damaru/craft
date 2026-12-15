// expect: E505 line 12
// expect: E505 line 12
// q: Q156
// `Cell(T)` requires `Copy(T)`: a concrete argument that is not `Copy`
// (`String`, which holds an exclusive `mut` view) is E505 at the type
// expression, naming `Cell`'s declaration `where`.  The compiler prints the
// diagnostic twice, so both are expected.
struct String { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

struct Box { c: Cell(String) }

fn main() -> i32 {
    return 0;
}
