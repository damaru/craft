// q: Q53 Q57
// expect: E304 line 8
// §10.9/concurrency.md §3: a top-level `const` is visible to every task, so
// its type must be `Sync`. A cell type (`Cell(T)` / `RefCell(T)`) is never
// `Sync`, so a top-level constant of that type is E304.
struct Cell { v: i32 }

const C: Cell = Cell { v: 0 };

fn main() -> i32 { return 0; }
