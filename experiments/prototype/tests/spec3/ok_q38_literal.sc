// Q38: alloc_own of a literal that gives the own(T) field; freed once
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    free(s);
}
