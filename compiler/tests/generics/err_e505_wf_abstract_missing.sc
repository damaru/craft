// expect: E505 line 1
// skip: M4b defect: well-formedness is not checked on a function signature, so `Cell(T)` without Copy(T) passes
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
