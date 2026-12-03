// expect: ok
// spec 10.2: after free the owner is reassigned, and the new allocation is used and freed
struct Cell {
    v: i32,
}

fn main() -> void {
    var b: own(Cell) = alloc_own(Cell);
    free(b);
    b = alloc_own(Cell);
    b.v = 1;
    free(b);
}
