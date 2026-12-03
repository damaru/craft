// Q43: a field or an element of a live owner is an owner too: assigning to it drops the old value
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    var b: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    b.c = alloc_own(Cell);
    var a: [2]own(Cell) = [2]own(Cell){alloc_own(Cell), alloc_own(Cell)};
    a[1] = alloc_own(Cell);
    free(b);
}
