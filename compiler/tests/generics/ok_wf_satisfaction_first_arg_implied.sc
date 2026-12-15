// q: Q156
// skip: M4b defect: a generic satisfaction's own type parameter is unresolved (E200) in its argument list
// Implied bounds hold in a satisfaction whose first argument is `S(params)`:
// the `where Copy(T)` of `Cell(T)` is available inside the satisfaction.
requirement Has(T: type) { }

struct Cell(T: type) where Copy(T) { v: T }

satisfy(T: type) Has(Cell(T)) { }

fn main() -> i32 {
    return 0;
}
