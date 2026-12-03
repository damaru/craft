// Q42 (spec 4.3a): a value struct with an own field moves as a whole, and is released once
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn eat(b: Box) -> void {
    const n: i32 = b.c.v;
}

fn main() -> void {
    var b: Box = Box { c: alloc_own(Cell) };
    b.c.v = 4;
    eat(b);
}
