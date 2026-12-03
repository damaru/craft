// expect: must be given (spec Q44)
// Q44 (R6-12): an omitted trailing element of a type containing own(T) is a compile error
struct Cell {
    v: i32,
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn main() -> void {
    var a: [2]own(Cell) = [2]own(Cell){mk()};
    a[1].v = 5;
}
