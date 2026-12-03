// expect: line 10
struct Cell {
    v: i32,
}
fn bump(c: mut(Cell)) -> void {
    c.v = c.v + 1;
}
fn main() -> void {
    const cell: own(Cell) = alloc_own(Cell);
    bump(&cell);
    free(cell);
}
