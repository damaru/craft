// mode: run
// q: Q156
// Implied bounds hold in a satisfaction whose first argument is `S(params)`:
// the `where Copy(T)` of `Cell(T)` is available inside the satisfaction.
requirement Has(T: type) { }

struct Cell(T: type) where Copy(T) { v: T }

satisfy(T: type) Has(Cell(T)) { }

fn main() -> i32 {
    return 0;
}
