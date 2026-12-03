// msg: place reached through a ref or mut borrow
// Q37: a field moved out of a mut parameter
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn f(m: mut(Box)) -> void {
    eat(m.c);
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    f(^s);
    free(s);
}
