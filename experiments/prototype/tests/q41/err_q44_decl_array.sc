// expect: without an initializer
// Q44: an array of own(T) declared without an initializer is a compile error
struct Cell {
    v: i32,
}

fn main() -> void {
    var a: [2]own(Cell);
}
