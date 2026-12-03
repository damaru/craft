// msg: omits field
// Q38: a literal without its own(T) field
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const b: Box = Box { };
}
