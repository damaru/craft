// expect: E505 line 7
// q: Q156
// An abstract use of `Cell(T)` without `Copy(T)` in scope is E505 with the
// hint to restate the constraint.
struct Cell(T: type) where Copy(T) { v: T }

fn bad(T: type, v: T) -> Cell(T) {
    unreachable();
}

fn main() -> i32 {
    return 0;
}
