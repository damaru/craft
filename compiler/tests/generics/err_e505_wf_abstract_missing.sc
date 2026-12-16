// expect: E505 line 9
// q: Q156
// Implied bounds come only from a function's parameter and return types
// (ISS-683): a `Cell(T)` written only in the body, when the signature never
// mentions it, still needs `Copy(T)` in the `where` clause.
struct Cell(T: type) where Copy(T) { v: T }

fn bad(T: type, v: T) -> T {
    const c: Cell(T) = Cell(T) { v: v };
    return v;
}

fn main() -> i32 {
    return 0;
}
