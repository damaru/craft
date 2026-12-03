// expect: without an initializer
// Q44 (R6-12): a declaration without an initializer of a type containing own(T) is a compile error
struct Cell {
    v: i32,
}

fn main() -> void {
    var c: own(Cell);
}
