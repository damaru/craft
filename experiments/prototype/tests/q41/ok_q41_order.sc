// Q41: own fields are released in reverse declaration order (first is released after second)
// c-before: ->second ; ->first
struct Cell {
    v: i32,
}

struct Pair {
    first: own(Cell),
    second: own(Cell),
}

fn main() -> void {
    const p: own(Pair) = alloc_own(Pair { first: alloc_own(Cell), second: alloc_own(Cell) });
    free(p);
}
