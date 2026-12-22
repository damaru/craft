// expect: E505 line 8
// q: Q156
// A holder propagates the constraint: `struct Holder(T) { c: Cell(T) }` needs
// `where Copy(T)` because `Cell(T)` does.  The private `Holder` reports its
// field once.
struct Cell(T: type) where Copy(T) { v: T }

struct Holder(T: type) { c: Cell(T) }

fn main() -> i32 {
    return 0;
}
