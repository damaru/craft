// Q44: an array literal that gives every own(T) element is accepted
struct Cell {
    v: i32,
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn main() -> void {
    var a: [2]own(Cell) = [2]own(Cell){mk(), mk()};
    a[1].v = 5;
}
