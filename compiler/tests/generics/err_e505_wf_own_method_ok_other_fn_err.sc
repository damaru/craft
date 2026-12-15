// expect: E505 line 1
// skip: M4b defect: well-formedness is not checked on a function signature, so the second fn passes
// q: Q156
// Implied bounds hold inside the type's own methods (the method needs no
// `where Copy(T)`), but an arbitrary generic function that names `Cell(T)`
// must restate the constraint.
struct Cell(T: type) where Copy(T) { v: T }

fn Cell(T: type).get(self: ref(Cell(T))) -> T {
    return self.v;
}

fn bad(T: type, c: Cell(T)) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
