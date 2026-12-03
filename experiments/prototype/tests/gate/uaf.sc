// expect: E002
struct Cell {
    v: u8,
}
fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    free(b);
    var x: u8 = b.v;
}
