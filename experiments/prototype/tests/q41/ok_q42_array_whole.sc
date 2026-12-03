// Q42: an array of own(T) moves as a whole (spec 4.3); the moved-to owner is released at scope end
struct Cell {
    v: i32,
}

fn main() -> void {
    var a: [2]own(Cell) = [2]own(Cell){alloc_own(Cell), alloc_own(Cell)};
    const b: [2]own(Cell) = a;
    const n: i32 = b[1].v;
}
