// expect: E002
// Q42 (R6-03, q05): an array of own(T) moves as a whole; the source is moved and cannot be used
struct Cell {
    v: i32,
}

fn main() -> void {
    var a: [1]own(Cell) = [1]own(Cell){alloc_own(Cell)};
    const b: [1]own(Cell) = a;
    const n: i32 = a[0].v;
}
