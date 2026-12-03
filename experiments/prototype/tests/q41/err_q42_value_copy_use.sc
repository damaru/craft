// expect: E002
// Q42 (R6-03, m53): a value struct with an own field is an owner; after a whole move it is unusable
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    var b: Box = Box { c: alloc_own(Cell) };
    const b3: Box = b;
    b.c.v = 1;
}
