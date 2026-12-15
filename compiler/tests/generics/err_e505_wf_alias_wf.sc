// expect: E505 line 1
// skip: M4c
// q: Q156
// Well-formedness through an alias: `CellOf(T) = Cell(T)` inherits `Cell`'s
// `where Copy(T)`, so `CellOf(String)` is E505 at the alias use.
struct String { v: mut(i32) }

struct Cell(T: type) where Copy(T) { v: T }

type CellOf(T: type) = Cell(T);

fn f(c: CellOf(String)) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
